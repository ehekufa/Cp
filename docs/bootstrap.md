# Reproducible bootstrap for the Ran core

[`compiler/bootstrap.rn`](../compiler/bootstrap.rn) is a small, standalone Ran-to-C11 compiler. It reads Ran source, scans and parses it, and emits C from the input. It does not read Rust-generated IR or embed a precomputed translation of itself. This is separate from the production `rn` command and the hybrid `--ran-parser` path.

On Linux with Cargo, a C++ compiler for the existing `rn` toolchain, and a system C11 compiler, run:

```sh
bash tools/bootstrap-check.sh
```

1. The existing `rn` toolchain builds `stage1` from `compiler/bootstrap.rn`.
2. `stage1` translates that same Ran source to C11. The system C compiler links it with the existing Ran C runtime to make `stage2`.
3. `stage2` translates its own source again, and the system C compiler makes `stage3`. `stage3` translates itself. All three emitted C files must match byte for byte. Steps 2 and 3 do not use `rn`, Rust, or the C++ generator.
4. Both later stages translate a separate fixture. Its compiled output is compared with the full interpreter. The script also verifies source locations for bad syntax, rejection of unsupported imports, and a checked integer overflow at runtime.

## Supported core and limits

- A single file with ASCII identifiers and strings, line comments, decimal `i64` literals (no leading zero except `0`), and the string escapes `\\`, `\"`, `\n`, `\r`, `\t`. Strings cannot contain `?` in this stage, so C11 trigraph handling cannot alter emitted text.
- Top-level bindings before functions, and `fn main()` plus functions with `i64`, `bool`, `str`, or `[i64]` parameters and no return value or an `i64`/`bool` result. Forward calls work through emitted prototypes.
- Scalar locals and globals (`i64`/`bool`), caller-owned buffers created directly with `alloc_array`, explicit `free`, array indexing and assignment, blocks in `if`/`else` and `while`, `break`, and `return`. `print` handles integers and direct string literals, not boolean formatting. Integer arithmetic uses the existing checked C runtime.
- `import "fs";` and `import "text";` are the only accepted imports. Byte-buffer intrinsics use borrowed array variables; buffer aliasing, array rebinding, and temporary owned arrays in arguments are outside this core. Use side-effect-free arguments and operands: C does not guarantee Ran's evaluation order for all expressions.
- This is a bootstrap translator for **trusted programs already valid in the core**, not a production type checker. It does not enforce every Ran rule (e.g. mutability, boolean conditions, import prerequisites). Unsupported features include project imports, Unicode identifiers, `f64`, `struct`, `enum`, `match`, `defer`, concurrency, and FFI. No changes are made to the production compiler or the Android host. It still uses the C compiler and runtime, not Singularity's assembler backend.

The executable reads `input.rn` from its current working directory with a capacity of 65,536 bytes. It writes `output.c` on success and prints `1`. Syntax or capacity errors print a code and 1-based line and byte column on separate lines (`101`: token, `102`: syntax, `103`: output/depth, `104`: missing `main`, `105`: unsupported import); the script formats those as `file:line:column`. Use a fresh directory or remove stale output before invoking it. I/O errors from the runtime already report the file involved.

This is self-hosting **for the restricted core only**. Replacing the production frontend and Singularity requires expanding semantics and code generation and passing the full Ran conformance suite without the Rust/C++ compiler.
