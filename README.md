# Ran / Singularity

[Русский](README.ru.md) · [Downloads (Releases)](https://github.com/ehekufa/ranlang/releases) · [Release checklist and quick start](docs/release.md)

**Singularity is Ran's primary compiler.** The lexer, checker and C11 generator are written in Ran. Bootstrapping from source needs Bash and a system C11 compiler, not Cargo, Rust, C++ or a VM.

```sh
./singularity bootstrap
./singularity run examples/hello.rn
./singularity check examples/arena_project
./singularity build examples/ffi_linked.rn --c-source tests/ffi_test_library.c -o ffi-demo
```

On Windows use Git Bash and MinGW GCC. Bootstrap builds a verified C11 snapshot and installs a relocatable SDK under `build/singularity-sdk`. Once installed, `check` needs no C compiler; `emit-c` needs one only for Amber projects; `build` and `run` use `CC` for generated C and any supplied `--c-source` translation units. [CLI and Android reference](docs/singularity.md) · [Compiler subset and reproducibility](docs/bootstrap.md).

## «It’s Time!» — Amber Memory

Amber builds a read-only array ahead of time. A **fuse** («Пломба») checks
its finished values before they can be embedded in the target program:

```ran
amber table: frozen [i64] = build(2) fuse increasing;

amber fn build(out: [i64]) {
    out[0] = 21;
    out[1] = 42;
}

amber fn increasing(values: frozen [i64]) -> bool {
    return values[0] < values[1];
}

fn main() {
    print(table[1]); // 42
}
```

If `increasing` returns `false`, the build fails without replacing any previous
output. The builder and predicate are absent from the final program.
[Amber guide](docs/amber.md) · `./singularity run examples/amber.rn`

## Optional `.rnc` libraries

Import lightweight [`.rnc` extensions](docs/rnc.md) for value classes and
statically resolved methods like `Vec2::new(3, 4)`. Classes compile to C
structs, with no C++ runtime or hidden class allocation.

```sh
./singularity run examples/rnc_project # 25
```

## Cloudline — 3D and 2D platformers

Cloudline is the playable demo in the root [`main.rn`](main.rn): **Skybound** (3D floating gardens) and **Lantern Run** (2D twilight ridge). Switch using **Worlds** or **1 / 2**; on Android use a thumbstick and a separate jump button. Both games share the same Ran physics, checkpoints and progression. The C/Raylib adapter handles rendering and input.

```sh
bash tools/package-cloudline.sh build/singularity-sdk build/cloudline-release
./build/cloudline-release/game/cloudline
```

[Windows and Android builds, controls, and level editing](games/cloudline/README.md). The combined desktop package and the Android game APK each meet a 2–8 MB packaging gate.

Android still supports a [native console APK](docs/singularity.md#android-aot-native-console-programs). The independent C libraries, including [cgui](cgui/), remain. Former VM-based game sources are retained for reference and do not automatically run in the new host.

```sh
bash tools/bootstrap-check.sh
```

The gate verifies the pinned C11 snapshot, byte-identical self-translation and native fixture output. [MIT License](LICENSE).
