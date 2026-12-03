# Singularity compiler and build driver

Singularity is Ran's primary compiler. Edit `compiler/bootstrap.rn` rather
than its generated `compiler/bootstrap.c` snapshot. A system C11 compiler
builds the snapshot into a seed; the seed compiles the Ran compiler into the
installed SDK and the installer checks that both emit identical C11.

```sh
./singularity bootstrap
./singularity check examples/bootstrap_project
./singularity run --check-leaks examples/arena_project
./singularity emit-c examples/backend_conformance.rn -o program.c
./singularity build examples/backend_conformance.rn -o program
```

Use Git Bash and MinGW GCC on Windows. `./singularity bootstrap /path/to/new-sdk`
chooses a different installation directory. Run `/path/to/new-sdk/bin/singularity`
directly or set `SINGULARITY_SDK`. The SDK is relocatable; CI publishes an SDK
archive for Linux, Windows and macOS. `CC` defaults to `cc` (MinGW `gcc` on Windows).

`run` invokes the temporary executable directly in the caller's working
directory, forwards arguments after `--` and returns its exit status. `check`
uses only the installed compiler. `emit-c` also uses a host C compiler when
the project runs an [Amber builder or fuse](amber.md). There is no VM or alternate
assembly backend. Unsupported syntax is reported rather than silently rerouted.
See [the supported Ran subset](bootstrap.md).

## Bundled Ran libraries

Use `import "std:file";`, `import "std:vec2";`, `import "std:arena";`, `import "std:color";`, or
`import "std:canvas";` from any project with the installed SDK. See the
[modules and current limits](stdlib.md). These imports do not fetch anything
or require a copy of the original checkout.

## Mixed C and Ran

Repeat `--c-source` for each C11 translation unit and `--c-include` for each
header search directory. To use prebuilt native libraries use `--link-search`,
`--link-lib` and, if necessary, `--link-arg` (one compiler-driver argument).
Singularity invokes the system toolchain or Android NDK; the Ran parser does
not parse C headers. Declare the signature in Ran using `unsafe extern "C"`.

```sh
./singularity run examples/ffi_linked.rn --c-source tests/ffi_test_library.c
```

Use only trusted C code and linker inputs. A failed compiler or linker does
not overwrite a prior output. The [`Cloudline`](../games/cloudline) renderer
is a mixed-source example with a real native library.

## Android AOT (native console programs)

The standalone SDK can cross-compile its [supported Ran core](bootstrap.md) into
an Android PIE executable. Install Android NDK 27.2.12479018 in the SDK, or set
`ANDROID_NDK_HOME` to a compatible NDK directory. The targets are `android-arm64`
(`arm64-v8a`) and `android-x86_64` (`x86_64`); both target Android API 23 or newer.
`--target` uses NDK Clang, not the desktop `CC`.

```sh
./ran-sdk/bin/singularity build examples/android_aot.rn --target android-arm64 -o ran-aot
adb push ran-aot /data/local/tmp/ran-aot
adb shell chmod 755 /data/local/tmp/ran-aot
adb shell /data/local/tmp/ran-aot
```

Use `android-x86_64` for an x86-64 emulator. For an installable, debug-signed APK
with both ABIs, run this from the checkout with JDK 17, Gradle 8.9 and Android
SDK/build-tools 35 installed (`GRADLE` can point to the executable):

```sh
bash tools/singularity-android-apk.sh ./ran-sdk/bin/singularity examples/android_aot.rn ./singularity-aot.apk
adb install -r ./singularity-aot.apk
adb shell am start -n dev.ran.aot/.MainActivity
```

This APK runs the packaged native executable as a child process, shows its stdout,
stderr and exit status, and does not contain Ran source assets or Rust/JNI
interpreter libraries. It is a console host for trusted programs, not a port of
cgui or the retired playground and graphical hosts. The AOT
packager does not bundle project assets or custom native libraries.

[«It’s Time!» / Amber Memory](amber.md) precomputes immutable `frozen [i64]`
arrays via a restricted native host builder. `check` validates without running
it; `emit-c`, `build`, and `run` materialize the data.

[`.rnc` source extensions](rnc.md) provide opt-in class declarations and
qualified methods. Import them from a Ran entry point; no C++ toolchain or
separate extension build is needed.
