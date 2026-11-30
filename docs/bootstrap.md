# Reproducible bootstrap for the Ran core

[`compiler/bootstrap.rn`](../compiler/bootstrap.rn) is a small, standalone Ran-to-C11 compiler. It reads Ran source, scans and parses it, and emits C from the input. It does not read Rust-generated IR or embed a precomputed translation of itself. It uses Ran `struct`, unit `enum`, and `match` internally, so every bootstrap generation exercises these features. This is separate from the production `rn` command and the hybrid `--ran-parser` path.

On Linux with Cargo, a C++ compiler for the existing `rn` toolchain, and a system C11 compiler, run:

```sh
bash tools/bootstrap-check.sh
```

1. The existing `rn` toolchain builds `stage1` from `compiler/bootstrap.rn`.
2. `stage1` translates that same Ran source to C11. The system C compiler links it with the existing Ran C runtime to make `stage2`.
3. `stage2` translates its own source again, and the system C compiler makes `stage3`. `stage3` translates itself. All three emitted C files must match byte for byte. Steps 2 and 3 do not use `rn`, Rust, or the C++ generator.
4. Both later stages translate a separate fixture. Its compiled output is compared with the full interpreter. The script also checks exact source locations for lexical, syntactic and semantic rejections, and controlled runtime errors for integer overflow and a double free.

## Supported core and limits

- A single file with ASCII identifiers and strings, line comments, decimal `i64` literals (no leading zero except `0`), and the string escapes `\\`, `\"`, `\n`, `\r`, `\t`. Strings cannot contain `?` in this stage, so C11 trigraph handling cannot alter emitted text.
- Top-level bindings and struct declarations before functions and `fn main()`, plus functions with `i64`, `bool`, `str`, or `[i64]` parameters and a void or scalar result. Forward calls and recursion use the collected signatures and emitted prototypes; initializers at global scope may call supported builtins, but not user functions.
- Typed locals and globals, lexical scopes and mutability, array indexing and assignment, blocks in `if`/`else`, `while` and counted `for`, `break`, `continue`, and `return`. `print` handles integers, booleans and strings. Integer arithmetic uses the checked C runtime, and string equality compares content.
- `struct` supports named `i64`/`int`, `bool`, `str`, and previously declared struct or enum fields, with literal fields in any order. Values copy by value, field reads may be chained, and mutation requires a mutable root binding. Structs cannot have array fields or cross function boundaries in this core. Limits are 64 direct fields, 256 scalar leaves, and 16 nested levels below the root.
- Unit `enum` declarations have up to 64 named variants without payloads. Enum values work in bindings, struct fields, function signatures, and equality comparisons. An enum is distinct from `i64` and from every other enum, even when variant names and numeric tags coincide. Payload variants are not implemented in this compiler yet.
- `match` works as an expression or a statement over `i64`, `bool`, `str`, and unit enums. It evaluates the scrutinee once; alternatives (`|`) and `_` are supported, and only the selected arm executes. Expression arms need a common scalar result type. Enums must be covered in both forms. For expressions, boolean patterns must cover both values or use `_`, while `i64` and `str` require `_`. Duplicate literal or enum patterns and combining `_` with other alternatives are rejected.
- `import "fs";` and `import "text";` enable their byte-buffer intrinsics. Put the imports before use. Array bindings own storage from `alloc_array`; array arguments are borrowed. `free` requires an owning variable (only `main` can free a global), and the generated C clears the variable when it frees it. This is not full lifetime analysis; heap leaks still require the runtime leak check. Buffer alias bindings, buffer rebinding, and temporary owned arrays in call arguments are outside this core.
- The Ran compiler itself checks variable scope, expression types, calls, returns, imports and assignment targets before writing any C. Use side-effect-free arguments and operands: C does not guarantee Ran's evaluation order for all expressions. This is still a **restricted core**. Unsupported features include project imports, Unicode identifiers, `f64`, `defer`, concurrency, and FFI. The production `rn` pipeline and the Android host are not replaced; this compiler emits C11, not machine code.

The executable reads `input.rn` from its current working directory with a capacity of 65,536 bytes. It writes `output.c` on success and prints `1`. Compile errors print a code and 1-based line and byte column on separate lines; the script formats those as `file:line:column`. Codes `101`–`105` cover token, syntax, capacity/depth, missing `main`, and unsupported import; `106`–`110` cover name resolution, types, mutability/ownership, invalid control flow or call arity, and a required import. Use a fresh directory or remove stale output before invoking it. I/O errors from the runtime already report the file involved.

This is self-hosting **for the restricted core only**. Replacing the production frontend and Singularity requires expanding semantics and code generation and passing the full Ran conformance suite without the Rust/C++ compiler.
