# Reproducible bootstrap for the Ran core

[`compiler/bootstrap.rn`](../compiler/bootstrap.rn) is a small, standalone Ran-to-C11 compiler. It reads Ran source, scans and parses it, and emits C from the input. It does not read Rust-generated IR or embed a precomputed translation of itself. It uses Ran `struct`, `enum` (including variants with fields), `match` bindings, and `defer` internally, so every bootstrap generation exercises these features. This is separate from the production `rn` command and the hybrid `--ran-parser` path.

On Linux or macOS with Cargo, a C++ compiler for the existing `rn` toolchain, and a system C11 compiler, run:

```sh
bash tools/bootstrap-check.sh
```

1. The existing `rn` toolchain builds `stage1` from `compiler/bootstrap.rn`.
2. `stage1` translates that same Ran source to C11. The system C compiler links it with the existing Ran C runtime to make `stage2`.
3. `stage2` translates its own source again, and the system C compiler makes `stage3`. `stage3` translates itself. All three emitted C files must match byte for byte. Steps 2 and 3 do not use `rn`, Rust, or the C++ generator.
4. Both later stages translate the core, cleanup, floating-point, aggregate-array, Unicode, time, FFI, concurrency, and multi-file project fixtures. Their compiled output is compared with the full interpreter, with runtime leak checks enabled. The script also checks positional entry paths, exact source locations for lexical, syntactic and semantic rejections, and controlled runtime errors for integer overflow, double free, and array access through an alias after `free`.

The same gate also runs all seven `examples/backend_*.rn` production fixtures through stage2 and stage3 and compares their results with the interpreter. For `examples/concurrency.rn`, cross-thread output order is intentionally unspecified, so the gate checks line counts and preserves order within each worker rather than requiring an identical total order.

The [standalone desktop SDK](singularity.md#standalone-desktop-sdk-self-hosted-c11-core) packages this compiler and its runtime. Its `check`, `emit-c`, `build`, and `run` commands work without the Rust/C++ frontend once the SDK is installed.

## Supported core and limits

- UTF-8 source, comments, identifiers, and strings. Identifiers use Unicode 16 alphabetic characters or `_` initially and also accept numeric characters in later positions; names are case-sensitive and not normalized. Malformed UTF-8 is rejected. Generated C uses ASCII identifiers derived from declaration IDs and fixed-width octal escapes for UTF-8 string bytes and `?`, independent of the system compiler's input charset and C trigraph handling. The scanner accepts decimal `i64` (no leading zero except `0`), decimal `f64` with a fraction or exponent, and the string escapes `\\`, `\"`, `\n`, `\r`, `\t`. Raw ASCII control bytes in strings remain unsupported.
- In each file, top-level bindings and type declarations precede functions. `fn main()` belongs to the entry file. Function signatures support `i64`, `f64`, `bool`, `str`, `[i64]`, or array-free enum parameters and a void, scalar, or array-free enum result. Forward calls and recursion use the collected signatures and emitted prototypes; initializers at global scope may call supported builtins, but not user functions.
- Typed locals and globals, lexical scopes and mutability, array indexing and assignment, blocks in `if`/`else`, `while` and counted `for`, `break`, `continue`, and `return`. `print` handles integers, floats, booleans, and strings. Integer arithmetic uses the checked C runtime, and string equality compares content.
- `struct` supports named `i64`/`int`, `f64`, `bool`, `str`, `[i64]`, and previously declared struct or enum fields, with literal fields in any order. Values copy by value, field reads may be chained, and mutation requires a mutable root binding. Structs cannot cross function boundaries in this core. Limits are 64 direct fields, 256 scalar leaves, and 16 nested levels below the root.
- `enum` declarations have up to 64 named variants. A variant can carry up to eight `i64`, `f64`, `bool`, `str`, `[i64]`, or previously declared unit-enum fields. Enums work in bindings and struct fields and are nominally typed. Unit enums also support equality and function signatures. Payload enums have a tagged-union C layout and copy by value. If no variant contains `[i64]`, they can be passed to and returned from Ran functions, enabling explicit `Ok(value)` / `Failed(reason)` results. Payload enums still cannot be compared for equality or used as payload fields of other enums.
- `match` works as an expression or statement over `i64`, `bool`, `str`, and enums. It evaluates the scrutinee once and only executes the selected arm. Payload fields can be bound as immutable names inside an arm, or skipped with `_`. In an alternative (`|`), payload fields must all be `_`. Expression arms need a common scalar or array-free enum result type. Enums must be covered in both forms. For expressions, boolean patterns must cover both values or use `_`, while `i64` and `str` require `_`. Duplicate literal or enum patterns and combining a whole-value `_` with other alternatives are rejected.
- `defer` accepts a statement or a block. It runs in reverse order at scope exit, including `return`, `break`, and `continue`. Return expressions are evaluated before cleanup. `defer` uses the bindings visible where it is declared and reads their values when it runs. A deferred block can have nested defers and local loops, but cannot return from its function or jump out to an enclosing loop. Cleanup applies to structured exits, not aborts from the C runtime.
- `f64` arithmetic and comparisons do not implicitly convert to or from `i64`. The scanner rejects literals that round to infinity and accepts underflows and subnormals; generated C converts the exact decimal spelling through `strtod` in the default C locale. The C build assumes IEEE binary64, round-to-nearest, and no fast-math; the script disables fused operations with `-ffp-contract=off`. Arithmetic can still produce NaN or infinity, including division by signed zero. Floats are allowed as `match` results, not as scrutinees or patterns. `import "math";` enables `sin`, `cos`, `sqrt`, `abs_f64`, `atan2`, and `rand`.
- `import "time";` enables `now_ms() -> i64`, `elapsed_ms(i64) -> i64`, and `delta_seconds(i64) -> f64` through the portable runtime clock.
- Array fields and payloads share the array on copy, rather than copying its elements. Bindings retain their references. Assignment retains the new value before releasing the old one; for enums only the active payload is retained or released. `match` holds its scrutinee alive through the selected arm and that arm's deferred cleanup, even if the source binding is reassigned. Implicit releases are registered when bindings are created and run in reverse order with the surrounding scope's defers. Array parameters borrow the caller's handle and hold a reference for the duration of the call.
- `[i64]` literals have up to 4096 elements and support empty literals and trailing commas. Literals can appear in binding initializers, assignments, function-call statements, and `print` expressions outside workers. This includes aggregate constructors in those contexts. The generated C retains the new array if the result is stored, then releases temporary references at the end of the statement; literal arrays require no `free` and cannot be manually freed.
- `spawn { ... }` starts a worker thread from a direct statement in `main` (up to 64 per program). Workers may print capture-free expressions using supported scalar operations and read-only math, text, and time intrinsics. They cannot use variables, arrays, FFI, user functions, or nested statements. No explicit `await` is available. The C wrapper joins every started worker before dropping globals, including when `main` returns early or a later launch fails. A failed launch runs `main`'s registered cleanup, then joins earlier workers and exits with status 1. Output can interleave between threads but keeps order within a worker.
- `import "fs";` and `import "text";` enable their byte-buffer intrinsics. Put the imports before use. Only the binding taking a fresh `alloc_array` may call `free` (only `main` can free a global). Dropping a reference is not `free`; allocation leaks are still reported by the runtime leak check. `free` clears the owning slot and invalidates all aliases; reading or writing their elements fails with a runtime diagnostic. Put fresh arrays in a binding before using them in aggregate constructors or call arguments. Rebinding a standalone array variable is still unsupported; mutable struct fields can be replaced with a reference to another array.
- The Ran compiler itself checks variable scope, expression types, calls, returns, imports and assignment targets before writing any C. Use side-effect-free arguments and operands: C does not guarantee Ran's evaluation order for all expressions. This is still a **restricted core**. The rest of the standard library and general concurrency remain incomplete. The production `rn` pipeline and the Android host are not replaced; this compiler emits C11, not machine code.

## Projects and diagnostics

To build a seed executable in the repository (Linux/macOS):

```sh
cargo run -- build compiler/bootstrap.rn --backend c -o ./ran-bootstrap
```

Run `./ran-bootstrap path/to/entry.rn` from the desired output directory. The entry argument may be an absolute or relative path (up to 4096 bytes), with spaces and UTF-8 names. Use no argument to retain the original `input.rn` protocol. `import "path.rh";` and `imp "path.rn";` at the beginning of a file load another source file. Paths beginning with `include/` are relative to the entry file's directory; other paths are relative to the importing file. Imports use `/` and ASCII letters, digits, `_`, `-`, and `.` in path components. Empty components, leading or trailing dots, and symlinks are not supported. Use one exact spelling per path, including its case. The existing `fs`, `text`, `math`, `time`, and `process` module imports are still supported.

The compiler visits dependencies in import order, processes each exact path once, and reports cycles at the import that closes the cycle. Types and globals are processed dependency-first; functions share a project-wide namespace and can call across files in either direction. The current limits are 64 files, 16 files on the active import chain (including the entry), 240 bytes per resolved path, and 256 KiB of combined source.

On success, the executable writes `output.c` in the invocation directory and prints `1`. On a compile error, it writes the origin to `error.path` (relative to the invocation directory, or absolute if the entry was specified that way) and prints the code, 1-based line, and 1-based **byte** column on three separate lines. The check script formats them as `file:line:column`. Codes `101`–`105` cover tokens, syntax, capacity/depth, missing `main`, and invalid or unreadable source paths; `106`–`110` cover name resolution, types, mutability/ownership, invalid control flow or call arity, and a required import; `111` is an import cycle and `112` is an invalid command line, `113` is an unsupported FFI form or a call without `unsafe`, and `114` is an unsupported `spawn` placement or worker expression. Use a fresh directory or remove stale `output.c` and `error.path` before invoking the compiler.

## Narrow C ABI

An `unsafe extern "C" { ... }` block may appear in the declaration section of an entry file or imported module, before that file's Ran functions. Each `fn` declaration names an ASCII C symbol, returns `i64`, and accepts up to six `i64` or `*const u8` parameters. A pointer parameter accepts a Ran `str` and borrows its NUL-terminated bytes. The compiler checks argument types and arity and requires an explicit `unsafe { expression }` around a call in a function body. Calls are not supported in global initializers or operands of `&&` and `||`.

Without `from`, the symbol is resolved by the system linker. Generated C uses the GCC/Clang assembly-label extension for an independent C name. A declaration `unsafe extern "C" from "./libexample.so" { ... }` instead resolves the native symbol via the runtime, using the operating system's library search rules. A missing dynamic library or symbol reports the library and symbol and exits with status 1. Both forms target a 64-bit C ABI. The declaration must match the real native ABI: the compiler cannot validate code in another binary. Use FFI only with trusted native libraries.

This is self-hosting **for the restricted core only**. Replacing the production frontend and Singularity requires expanding semantics and code generation and passing the full Ran conformance suite without the Rust/C++ compiler.

## Explicit results and arenas

The standalone compiler supports passing and returning tagged results without
arrays. Use `match` to handle errors explicitly. This is not a new exception
mechanism or Zig source compatibility. The [arena example](../examples/arena_project)
also demonstrates an Odin-inspired bump allocator written entirely in Ran:

```sh
./ran-sdk/bin/singularity run --check-leaks examples/arena_project
```

The caller supplies one zeroed `[i64]` from `alloc_array`, calls `arena_init`,
and owns the eventual `free`. `arena_alloc` returns a checked `(offset, length,
generation)` or a typed failure without allocating more memory. Accessors
check bounds, and `arena_reset` makes previous generations invalid even when
an offset is reused. New allocations are zeroed. Use handles unchanged with
the same arena, do not write the reserved header directly, and do not share an
arena concurrently. Handles are not opaque capabilities and do not keep the
storage alive. The SDK ships the example module at
`share/singularity/include/arena.rh`; copy it to your project's `include/`.
