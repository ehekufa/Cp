# Ran roadmap

## Current architecture

- Singularity is the main CLI. Its compiler is written in Ran, emits C11 and builds successive generations of itself. The portable snapshot and C runtime bootstrap without Cargo, Rust or C++.
- Neon Vault is an ahead-of-time compiled 3D game, with Ran logic and a narrow C/Raylib presentation layer. Mixed C sources and native libraries can be linked directly by the launcher.
- Android AOT uses the NDK and a native console APK. Cgui and physics remain independently buildable native libraries. The former VM-dependent GUI hosts and source execution ABI were removed, not silently emulated.

## Next

1. Implement native string ownership and the JSON/string file APIs; add compatibility cases for file errors, invalid UTF-8 and normal round trips.
2. Expand compilation of existing Ran code: sequence aggregate and indexed assignment operands, support more ownership-safe aggregate boundaries and cooperative task APIs, and grow the native conformance suite.
3. Provide a native graphics-host ABI for ahead-of-time compiled applications before reintroducing the existing games or playground. Do not reintroduce an interpreter as a fallback.
4. Expand the main CLI and compiler subset without requiring a new host-language toolchain.

[Bootstrap and limits](bootstrap.md) · [Zig and Odin influences](zig-odin-direction.md) · [Android AOT](singularity.md#android-aot-native-console-programs)
