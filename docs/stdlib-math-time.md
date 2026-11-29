# C+ floating-point, math, and time (interpreter milestone)

This milestone adds native `f64` scalar values to the C+ lexer, type checker, IR, and IR interpreter. Decimal and exponent literals are supported (`0.25`, `1e-3`); arithmetic, comparisons, assignment, function parameters/returns, struct fields, and `print` work without fixed-point scaling.

```cplus
import "math";
import "time";

fn length(x: f64, y: f64) -> f64 {
    return sqrt(x * x + y * y);
}

fn main() {
    let distance = length(3.0, 4.0);
    print(distance); // 5
    let start = now_ms();
    print(delta_seconds(start) >= 0.0);
}
```

## APIs

- `import "math";`: `sin(f64)`, `cos(f64)`, `sqrt(f64)`, `atan2(y, x)`, `abs_f64(f64)`, and `rand() -> f64` in `[0, 1)`.
- `import "time";`: `now_ms() -> i64` returns monotonic milliseconds since the timer's first use; `elapsed_ms(start_ms) -> i64` returns elapsed milliseconds; `delta_seconds(start_ms) -> f64` returns elapsed seconds.

No implicit conversions are performed between `i64` and `f64`. `f32` is not implemented. `rand` is a non-cryptographic PRNG and must not be used for security-sensitive values.

**Backend status:** the generated C backend now supports `f64` literals, local/global scalar declarations, assignment, unary negation, arithmetic, numeric comparisons, and `print`. The same-path conformance test is `examples/backend_f64.cp` and runs in CI against both the interpreter and emitted C. The C backend also handles the frontend's current non-nested `struct` subset: its fields are lowered to separate typed IR variables, so field initialization, reads, and mutation work without a C aggregate layout or struct ABI. `examples/backend_struct.cp` exercises this with `f64`, integer, boolean, and string fields. Nested structs, passing/returning structs, and C `struct` interop remain unsupported. The C backend now also supports the current `[i64]` array IR subset: literal/allocated arrays, indexing, indexed mutation, `array_len`, and explicit `free`; the runtime checks bounds, allocation limits, and invalid frees; assigning an array shares its storage, and arrays declared in lowered lexical scopes release their references on scope exit. `examples/backend_arrays.cp` is the parity case. Other element types, generic slices, pointer borrowing, and allocator APIs are not yet supported. Non-recursive user functions with scalar parameters/returns and `[i64]` parameters are expanded inline by the C backend; `examples/backend_functions.cp` covers nested calls, returns, and array arguments. Recursive calls, struct parameters/returns, and external C function generation from C+ functions remain unsupported. The generated C backend now implements the documented math/time calls (`sin`, `cos`, `sqrt`, `atan2`, `abs_f64`, `rand`, `now_ms`, `elapsed_ms`, and `delta_seconds`); Unix-like native builds link the C math library. `examples/backend_math_time.cp` is the parity case. These intrinsics are still unsupported by the Singularity assembly backend, so native builds use the C fallback for them. This is an incremental backend milestone, not full Zig-level language parity.
