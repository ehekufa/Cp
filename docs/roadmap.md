# Ran roadmap

## Current architecture

- The checkout `rn` driver uses a Rust lexer/type checker and a C++ generator. `run` executes the compiled C11 program as a child process. The Linux x86-64 assembly backend is available for a smaller subset.
- The standalone compiler is written in Ran, emits C11 and builds successive generations of itself. Its installed toolchain requires no Rust or C++.
- Android AOT uses the NDK and a native console APK. Cgui and physics remain independently buildable native libraries. The former VM-dependent GUI hosts and source execution ABI were removed, not silently emulated.

## Next

1. Implement native string ownership and the JSON/string file APIs; add compatibility cases for file errors, invalid UTF-8 and normal round trips.
2. Expand compilation of existing Ran code: sequence aggregate and indexed assignment operands, support more ownership-safe aggregate boundaries and cooperative task APIs, and grow the native conformance suite.
3. Provide a native graphics-host ABI for ahead-of-time compiled applications before reintroducing the existing games or playground. Do not reintroduce an interpreter as a fallback.
4. Retire the Rust/C++ bootstrap driver once the standalone toolchain covers the supported CLI and native tests on all target platforms.

[Bootstrap and limits](bootstrap.md) · [Zig and Odin influences](zig-odin-direction.md) · [Android AOT](singularity.md#android-aot-native-console-programs)
