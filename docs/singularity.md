# Singularity build driver

Singularity is Ran's compiler and build driver. The existing `rn` CLI remains the production driver; the standalone desktop SDK below is an independent C11 path for the self-hosted Ran core. The native generator emits x86-64 assembly on Linux; `CC` still assembles and links it with Ran's small C runtime. The C11 path emits C instead of assembly and compiles it with `CC`. The existing `rn` driver builds its C++ generator with `CXX` from the Ran SDK checkout. It is not the standalone compiler described below.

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

## Standalone desktop SDK (self-hosted C11 core)

Use an existing bootstrap executable as a trusted seed. If you do not have one, the existing `rn` can build it once:

```sh
cargo run -- build compiler/bootstrap.rn --backend c -o /tmp/ran-seed
bash tools/singularity-install.sh /tmp/ran-seed ./ran-sdk
./ran-sdk/bin/singularity check examples/bootstrap_project
./ran-sdk/bin/singularity emit-c examples/backend_conformance.rn -o program.c
./ran-sdk/bin/singularity build examples/backend_language_features.rn -o program
./program
```

On Windows, use Git Bash with MinGW GCC and a seed with an `.exe` suffix. Choose an existing parent directory and a new SDK destination. The installer builds a successor and verifies that it emits identical C11 for its own source before publishing the SDK. The installed directory is relocatable and contains the Ran compiler, a Bash launcher, the C runtime and Unicode data, and the Ran compiler source. It no longer needs the checkout, Cargo, `rustc`, or a C++ compiler. The desktop CI artifact `singularity-standalone-<host>` contains `singularity-sdk.tar.gz`; extract it on the matching host platform to preserve executable permissions. Add the SDK's `bin` directory to `PATH` or invoke its launcher directly.

`check` and `emit-c` do not invoke `CC`. `build` requires a system C11 compiler and linker (`CC`, default `cc` or `gcc` on Windows) and accepts `--link-search` and `--link-lib` for linked C ABI symbols. Use `-o` to choose an output path; otherwise output is placed beside the entry file. The launcher uses private scratch directories, formats Ran diagnostics as `file:line:byte-column`, and replaces an existing artifact only after a successful build. A directory input selects `main.rn`.

To build another compiler using only the installed SDK:

```sh
./ran-sdk/bin/singularity build ./ran-sdk/share/singularity/bootstrap.rn -o ./ran-next
```

The stage-only check (`bash tools/singularity-check.sh <seed>`) relocates the package, builds another compiler, compares self-translation byte for byte, and tests all seven shared `backend_*.rn` fixtures outside the checkout with Rust and C++ commands blocked. See [bootstrap.md](bootstrap.md) for the supported language subset. This SDK does **not** implement `--backend native`, `emit-asm`, or `--android`, and does not replace the production `rn` or any system compiler/linker.

## Android and GitHub Actions

`rn build --android` validates the Ran project and delegates APK packaging to Gradle. This checkout uses Gradle 8.9, JDK 17, Android SDK 35, NDK 27.2.12479018 and the `aarch64-linux-android` / `x86_64-linux-android` Rust targets. The driver uses `GRADLE` if set, then the project's wrapper if present, then `gradle` on PATH. Set `ANDROID_SDK_ROOT`, `ANDROID_HOME`, or `sdk.dir` in `local.properties`.

The APK links native Android host libraries and packages `.rn` assets. The host still interprets those assets; the Linux x86-64 generator does not emit Android machine code. GitHub Actions exercises the `rn build --android` route for the debug APK; the existing release/signing workflow remains in place.

## Design influences

The Zig-style ideas used here are explicit capability selection, distinguishable build failures and checked arithmetic. The Odin-style resource model keeps allocation and cleanup under the caller's control (`alloc_array`, `defer`, and explicit [text buffers](stdlib-text.md)), with a narrow C/host boundary. These are independently implemented ideas, not code copied from Zig or Odin. The [self-hosting roadmap](zig-odin-direction.md) tracks what remains.
