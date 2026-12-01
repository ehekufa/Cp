# Ran / Singularity

[Русский](README.ru.md)

**Singularity is Ran's primary compiler.** The lexer, checker and C11 generator are written in Ran. Bootstrapping from source needs Bash and a system C11 compiler, not Cargo, Rust, C++ or a VM.

```sh
./singularity bootstrap
./singularity run examples/hello.rn
./singularity check examples/arena_project
./singularity build examples/ffi_linked.rn --c-source tests/ffi_test_library.c -o ffi-demo
```

On Windows use Git Bash and MinGW GCC. Bootstrap builds a verified C11 snapshot and installs a relocatable SDK under `build/singularity-sdk`. Once installed, `check` and `emit-c` do not invoke `CC`; `build` and `run` use `CC` for generated C and any supplied `--c-source` translation units. [CLI and Android reference](docs/singularity.md) · [Compiler subset and reproducibility](docs/bootstrap.md).

## Neon Vault — native 3D game

Collect three cells, avoid the patrol, and reach the gate before the oxygen runs out. **WASD / arrows** move, **R** restarts, and **Esc** quits. Ran implements the game simulation and original soundtrack synthesis; C implements the Raylib window, graphics, input and audio bridge.

Desktop: Linux and Windows x86-64. Android: ARM64 and x86-64 with on-screen controls.

On Linux with CMake and X11/OpenGL development packages:

```sh
bash tools/package-neon-vault.sh build/singularity-sdk build/neon-vault-release
./build/neon-vault-release/game/neon-vault
```

CI enforces **2–8 MB** for the desktop game + SDK bundle (unpacked) and the signed Android game APK. [Launch, controls and platform build instructions](games/neon-vault/README.md).

Android still supports a [native console APK](docs/singularity.md#android-aot-native-console-programs). The independent C libraries, including [cgui](cgui/), remain. Former VM-based game sources are retained for reference and do not automatically run in the new host.

```sh
bash tools/bootstrap-check.sh
```

The gate verifies the pinned C11 snapshot, byte-identical self-translation and native fixture output. [MIT License](LICENSE).
