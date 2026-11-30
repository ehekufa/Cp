# Singularity build driver

Singularity is Ran's compiler and build driver, exposed by the existing `rn` CLI. The native generator emits x86-64 assembly on Linux; `CC` still assembles and links it with Ran's small C runtime. The C11 path emits C instead of assembly and compiles it with `CC`. Neither path is a standalone assembler/linker, a replacement for Cargo/Clang, or a self-hosted compiler. At present the driver builds the C++ generator with `CXX` from the Ran SDK checkout.

```sh
rn build examples/singularity_f64.rn --backend native -o singularity-demo
rn emit-asm examples/singularity_f64.rn -o singularity-demo.s
rn build examples/backend_language_features.rn --backend c -o features
rn build . --android -o ran-debug.apk
```

- `--backend auto` (default) tries native codegen, then C11 **only** if the generator explicitly reports unsupported syntax or target. A CXX, generator, assembler, or linker failure is not treated as a portability fallback.
- `--backend native` and `emit-asm` never fall back. Native codegen handles a subset: local `i64`, `bool`, `str`, and `f64`, scalar expressions/branches, printing, and simple linked C FFI. SSE2 is used for `f64`; comparisons account for unordered NaN operands. Functions, arrays, globals and other unsupported constructs use the portable path when available. The C11 backend also has language/host limitations; interpreter support does not guarantee native support.
- Both compiled paths check signed `i64` arithmetic. Overflow and integer division by zero produce a runtime diagnostic and exit with status 1, rather than wrapping, invoking C undefined behavior, or exposing an x86 divide trap. Runtime arithmetic errors currently report the reason, not a Ran source coordinate.
- The CLI reports source errors as `file:line:column`, with a snippet and caret when available. This applies to project imports as well as the entry file, with either frontend; build stages and external tools report their own diagnostics. A failed desktop linker/generator does not overwrite the previous artifact.

## Android and GitHub Actions

`rn build --android` validates the Ran project and delegates APK packaging to Gradle. This checkout uses Gradle 8.9, JDK 17, Android SDK 35, NDK 27.2.12479018 and the `aarch64-linux-android` / `x86_64-linux-android` Rust targets. The driver uses `GRADLE` if set, then the project's wrapper if present, then `gradle` on PATH. Set `ANDROID_SDK_ROOT`, `ANDROID_HOME`, or `sdk.dir` in `local.properties`.

The APK links native Android host libraries and packages `.rn` assets. The host still interprets those assets; the Linux x86-64 generator does not emit Android machine code. GitHub Actions exercises the `rn build --android` route for the debug APK; the existing release/signing workflow remains in place.

## Design influences

The Zig-style ideas used here are explicit capability selection, distinguishable build failures and checked arithmetic. The Odin-style resource model keeps allocation and cleanup under the caller's control (`alloc_array`, `defer`, and explicit [text buffers](stdlib-text.md)), with a narrow C/host boundary. These are independently implemented ideas, not code copied from Zig or Odin. The [self-hosting roadmap](zig-odin-direction.md) tracks what remains.
