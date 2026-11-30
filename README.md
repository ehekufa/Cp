# Ran

[Русский](README.ru.md)

Ran is a small compiled language with `.rn` programs, `.rh` project headers, explicit resource management, and a native C ABI. There is no VM or interpreter in this checkout.

## Run a program

With Rust/Cargo and a system C/C++ toolchain installed, run the transitional `rn` driver from the checkout:

```sh
cargo run -- run examples/hello.rn
cargo run -- run --check-leaks examples/manual_memory.rn
cargo run -- new my-app
cargo run -- run my-app
```

`rn run` compiles a temporary C11 executable and starts it in your working directory. Pass program arguments after `--`. `check` validates source; `emit-c` emits C11; `build` publishes an executable. `build --backend native` and `emit-asm` select the restricted Linux x86-64 machine-code path without using the C generator. `build --backend auto` falls back only to another compiler backend, never to an interpreter.

```sh
cargo run -- build examples/hello.rn --backend c -o ./hello
./hello
```

## Use the self-hosted compiler

```sh
cargo run -- build compiler/bootstrap.rn --backend c -o ./ran-seed
bash tools/singularity-install.sh ./ran-seed ./ran-sdk
./ran-sdk/bin/singularity run --check-leaks examples/arena_project
```

On Windows, use Git Bash with MinGW GCC and give the seed an `.exe` suffix. After installation, the relocatable SDK does not need Rust, Cargo, C++ or the checkout. Its compiler is written in Ran. `check` and `emit-c` need no system compiler; `run` and `build` need a C11 compiler and linker. [Supported language core and reproducible bootstrap](docs/bootstrap.md) · [SDK documentation](docs/singularity.md).

## Android

Use Android AOT to compile and package a native console application for ARM64 and x86-64. The APK contains no Ran source assets or VM. With an installed SDK, Android NDK, JDK and Gradle:

```sh
bash tools/singularity-android-apk.sh ./ran-sdk/bin/singularity examples/android_aot.rn ./singularity-aot.apk
```

[Requirements and instructions](docs/singularity.md#android-aot-native-console-programs).

The former Android playground, Raylib script host, source-execution C ABI, experimental `--ran-parser` / `--ran-lexer` flags, and interpreter-only JSON/string file operations were retired with the VM. The game sources are retained as reference examples, not runnable demos. The independent [`cgui`](cgui/) and [native physics libraries](docs/raylib-3d.md) remain.

## Validate

```sh
cargo test
bash tools/bootstrap-check.sh
```

The bootstrap gate checks three compiler generations and runs native fixtures against expected output, including generated files, FFI and leak checks. See the [roadmap](docs/roadmap.md) for remaining work on the self-hosted compiler and native hosts.

[MIT License](LICENSE)
