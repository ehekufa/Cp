# C+ FFI design and implementation contract

This document tracks the foreign-function interface. The reverse embedding direction has a stable surface in [`include/cplus.h`](../include/cplus.h): C hosts can run C+ source or discover the root menu, and must free returned UTF-8 strings with `cplus_free_string`. A first, deliberately narrow C+ → C interpreter FFI slice is now implemented; it is not yet a general linker/plugin system and has not been built in this environment.

## Goals

- Call existing C libraries from C+ on desktop and Android without moving application/game logic into Java or C glue.
- Export selected C+ functions through a stable C ABI so C, C++, Java/JNI, and other runtimes can call them.
- Keep declarations portable and explicit; make ownership, nullability, and unsafe operations visible in source.
- Use one declaration model for the CLI/native backend and Android runtime. Unsupported ABI combinations must fail with a compile-time diagnostic, not silently change behavior.

## Proposed source syntax

The syntax accepted by the current prototype is limited to `i64` values and NUL-terminated C strings (`*const u8`); declarations must precede `fn main`, calls must appear inside an `unsafe { ... }` expression, and the current interpreter resolves a symbol from the process/system runtime:

```cp
unsafe extern "C" {
    fn llabs(value: i64) -> i64;
    fn strlen(value: *const u8) -> i64;
}

fn main() {
    let magnitude = unsafe { llabs(-17) };
    let length = unsafe { strlen("C+ FFI") };
    print(magnitude);
    print(length);
}
```

The prototype supports up to six arguments, `i64` return values, and 64-bit C ABIs. It resolves symbols from the current process/system libraries (`dlsym` on Linux/Android/macOS, UCRT lookup on Windows); it does **not** yet load project-selected plugin libraries, generate bindings, or support native `cp build`/`emit-c` calls. Only call trusted symbols with the exact declared signature. This interpreter FFI is an unsafe capability, not a sandbox.

A later `#[link(name = "...", kind = "dylib")]`/project-manifest mechanism will select libraries. The exact attribute spelling is provisional until the project/package format exists. A raw symbol is never guessed from a C header; generated bindings or an explicit declaration must provide its ABI signature.

## Next ABI expansion

After the current integer/string system-symbol interpreter slice is tested on all targets, implement end-to-end:

- Library selection/loading from project configuration, not hard-coded system symbol lookup.
- `void`, fixed-width integer, `usize`, `f32`/`f64`, and explicitly typed pointer parameters/returns with correct per-target calling conventions.
- C-compatible `#[repr(C)]` records after record layout has a specification.
- Native C backend call generation and link flags, matching the interpreter declaration model.
- Calling a C test library from CLI-built programs and from Android's shared runtime.
- Exporting selected C+ functions as unmangled `extern "C"` symbols and calling them from a C test harness.
- Header/binding generation as a separate tool step; no text-based or regex-based source rewriting.

Variadic functions, C++ name mangling/classes/exceptions, callbacks, async callbacks across JNI, and ownership of foreign allocations are out of the initial subset. They require explicit extensions and separate safety tests.

## Safety and portability rules

- Rust implementation details never define the public ABI by accident: the ABI is explicitly `C`, and exported names/layouts are tested from C.
- Raw pointers cannot be dereferenced in safe C+ code. `unsafe` is required for raw FFI calls unless wrapped by a checked safe API.
- Strings are not implicitly interchangeable with C strings. `CString`/`CStr`-style conversion must state encoding, termination, nullability, and who frees memory.
- A foreign function's declared signature must match the linked symbol. A mismatch is undefined behavior; the compiler can validate syntax/types, while integration tests validate known bindings.
- CLI and Android currently share the interpreter call path, but native backend parity is missing. Platform-specific library names and loader behavior must move into manifest/build configuration.
- Current `unsafe` FFI can call exported symbols in the process/system runtime. Run only trusted `.cp` source while this capability is enabled; a future sandboxed interpreter must disable it unless a registered host capability grants a specific call.

## Acceptance tests

Already added as source tests (must be run in CI):

- Call a known C runtime symbol with an integer argument and a C string argument; verify the result.
- Reject FFI calls outside `unsafe`, wrong argument counts/types, unsupported declarations, and missing symbols with clear errors.
- Exercise the same interpreter FFI through the exported Rust C ABI used by Android/JNI.

Before general FFI is considered complete:

1. Compile a tiny C shared/static test library in CI and call it from a C+ executable.
2. Test integer, float, pointer, string conversion, null/error, and exported-symbol cases.
3. Build and invoke an Android/JNI test binding against the same declaration and verify results on supported ABIs.
4. Verify library loading, mismatched signatures where detectable, and unsupported targets produce clear diagnostics.
5. Run memory-safety tests for ownership wrappers; raw pointer calls stay explicitly unsafe.
