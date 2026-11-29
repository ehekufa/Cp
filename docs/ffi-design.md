# C+ FFI design and implementation contract

This document tracks the foreign-function interface. The reverse embedding direction has a stable surface in [`include/cplus.h`](../include/cplus.h): C hosts can run C+ source or discover the root menu, and must free returned UTF-8 strings with `cplus_free_string`. A deliberately narrow C+ → C FFI is implemented in the interpreter and CLI C backend; the interpreter and C fallback can dynamically load a named library. It is not yet a general ABI or plugin system. Cross-platform compiler validation runs in CI.

## Goals

- Call existing C libraries from C+ on desktop and Android without moving application/game logic into Java or C glue.
- Export selected C+ functions through a stable C ABI so C, C++, Java/JNI, and other runtimes can call them.
- Keep declarations portable and explicit; make ownership, nullability, and unsafe operations visible in source.
- Use one declaration model for the CLI/native backend and Android runtime. Unsupported ABI combinations must fail with a compile-time diagnostic, not silently change behavior.

## Proposed source syntax

The syntax accepted by the current prototype is limited to `i64` values and NUL-terminated C strings (`*const u8`); declarations must precede `fn main`, calls must appear inside an `unsafe { ... }` expression, and symbols can be resolved from the process/system runtime or a named shared library:

```cp
unsafe extern "C" {
    fn llabs(value: i64) -> i64;
}

unsafe extern "C" from "./libtext.so" {
    fn cplus_text_length(value: *const u8) -> i64;
}

fn main() {
    let magnitude = unsafe { llabs(-17) };
    let length = unsafe { strlen("C+ FFI") };
    print(magnitude);
    print(length);
}
```

The prototype supports up to six arguments (`i64` or `*const u8`), `i64` return values, and 64-bit C ABIs. `cp run` resolves symbols from the current process/system libraries or loads the library named by `from` (`.so`/`.dylib` on Unix-like platforms, `.dll` on Windows). The native Box2D/Box3D facade uses `from "cplus_physics"`; desktop and Android CMake build/package this shared bridge alongside the host, while the bridge statically links the upstream engines. The C fallback can also emit a runtime loader call for `from`; Singularity currently falls back to the C backend when it sees this binding. For ordinary link-time dependencies, pass `--link-lib NAME`, `--link-search DIR`, and, when needed, `--link-arg ARG`. Named dynamic libraries still need to be present at the specified path on the target machine. Only call trusted symbols with the exact declared signature. FFI is unsafe, not a sandbox.

A later project-manifest mechanism may select and package libraries. The exact syntax is provisional until the project/package format exists. A raw symbol is never guessed from a C header; an explicit declaration must provide its ABI signature.

## ABI support boundaries

The goal is a practical middle ground between C's directness and C++'s richer organization: common scalar bindings should stay lightweight, while ABI-sensitive features remain explicit rather than being inferred from C/C++ headers. Planned support boundaries are:

- `f32`/`f64`: direct C ABI scalars only after target-specific calling-convention tests; no implicit widening, varargs, or platform-dependent `long double` in the initial extension.
- Pointers: explicit typed raw pointers, nullable only where declared, and callable only in `unsafe`; C strings remain distinct from arbitrary byte pointers. Ownership and deallocation must be stated by wrappers, not guessed by the FFI.
- Structs: C-compatible layout only when explicitly marked and tested; ordinary C+ structs/methods are not automatically ABI-compatible. No C++ classes, constructors, exceptions, vtables, or name mangling.
- Callbacks: defer until callback lifetime, thread affinity, panic/error propagation, and Android/JNI teardown rules can be represented and tested. No implicit closure-to-function-pointer conversion.

## Next ABI expansion

Next, implement end-to-end:

- Project-manifest library selection and target packaging; the CLI link flags and explicit `from` paths are manual build/runtime interfaces today.
- `void`, fixed-width integer, `usize`, `f32`/`f64`, and explicitly typed pointer parameters/returns with correct per-target calling conventions.
- C-compatible `#[repr(C)]` records after record layout has a specification.
- Using the same declared native bindings from Android's shared runtime.
- Exporting selected C+ functions as unmangled `extern "C"` symbols and calling them from a C test harness.
- Header/binding generation as a separate tool step; no text-based or regex-based source rewriting.

Variadic functions, C++ name mangling/classes/exceptions, callbacks, async callbacks across JNI, and ownership of foreign allocations are out of the initial subset. They require explicit extensions and separate safety tests.

## Safety and portability rules

- Rust implementation details never define the public ABI by accident: the ABI is explicitly `C`, and exported names/layouts are tested from C.
- Raw pointers cannot be dereferenced in safe C+ code. `unsafe` is required for raw FFI calls unless wrapped by a checked safe API.
- Strings are not implicitly interchangeable with C strings. `CString`/`CStr`-style conversion must state encoding, termination, nullability, and who frees memory.
- A foreign function's declared signature must match the linked symbol. A mismatch is undefined behavior; the compiler can validate syntax/types, while integration tests validate known bindings.
- Android continues to use the interpreter call path; CLI `cp build` and `cp emit-c` now support the same narrow declaration subset. Platform-specific library names, packaging, and loader behavior must move into manifest/build configuration.
- Current `unsafe` FFI can call exported symbols in the process/system runtime. Run only trusted `.cp` source while this capability is enabled; a future sandboxed interpreter must disable it unless a registered host capability grants a specific call.

## Acceptance tests

Current acceptance tests in `examples/backend_conformance.cp`, `examples/ffi_linked.cp`, and CI:

- Run the same `let mut`/`if`/`while`/boolean/FFI sample through the interpreter, Linux Singularity build, and C emitter; compare output.
- Compile a tiny static C library and call it from both native `cp build` and `cp emit-c` builds using explicit link search/library options.
- Reject FFI calls outside `unsafe`, wrong argument counts/types, unsupported declarations, and missing symbols with clear errors.
- Exercise the interpreter FFI through the exported Rust C ABI used by Android/JNI.

Before general FFI is considered complete:

1. Test integer, float, pointer, string conversion, null/error, and exported-symbol cases.
2. Build and invoke an Android/JNI test binding against the same declaration and verify results on supported ABIs.
3. Verify runtime library loading, mismatched signatures where detectable, and unsupported targets produce clear diagnostics.
4. Run memory-safety tests for ownership wrappers; raw pointer calls stay explicitly unsafe.
