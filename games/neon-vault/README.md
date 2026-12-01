# Neon Vault

A native 3D escape game. Collect the three amber energy cells, avoid the patrol,
and reach the gate before oxygen runs out. The exit turns green once powered.

| Platform | Run | Controls |
| --- | --- | --- |
| Linux x86-64 | Extract the archive and run `./neon-vault-release/game/neon-vault` on an OpenGL desktop. | WASD or arrows, R to restart, Esc to quit. |
| Windows x86-64 | Extract the archive and open `neon-vault-release/game/neon-vault.exe`. Keep the WAV files next to the EXE. | WASD or arrows, R to restart, Esc to quit. |
| Android 6.0+ (ARM64 / x86-64) | Install the debug APK with `adb install -r neon-vault.apk` or open it on the device and allow installation from that source. Open **Neon Vault** in the app launcher. | Landscape mode. Hold the on-screen arrows to move; tap **RESTART** to reset. |

All three builds share the Ran simulation and the two original tracks generated
in Ran. The C adapter handles OpenGL/OpenGL ES rendering, input, and optional
audio playback. The desktop downloads include the Singularity SDK; the Android
APK bundles only the game, not the SDK or an interpreter.

## Build from source

On Linux with CMake and the OpenGL/X11 development packages, or Windows from
Git Bash with MinGW GCC, `mingw32-make`, binutils, and CMake on `PATH`:

```sh
./singularity bootstrap
bash tools/package-neon-vault.sh build/singularity-sdk build/neon-vault-release
```

For the Android debug APK, build on Linux with CMake, JDK 17, Gradle 8.9, and
Android SDK platform 35, build-tools 35.0.0, and NDK 27.2.12479018 installed:

```sh
./singularity bootstrap  # skip if the SDK is already installed
bash tools/package-neon-vault-android.sh build/singularity-sdk build/neon-vault.apk
```

Packaging fails unless the desktop bundle (unpacked) or signed APK (as
installed from the download) is between 2 and 8 million bytes.
