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

## Pin the Ran SDK for a project

In an existing project directory, run `singularity init .` to create
`ran.toml` without overwriting an existing file. This does not create or
modify `main.rn`. The generated manifest looks like this:

```toml
[package]
name = "my-tool"
version = "0.1.0"
ran = "1.0.0"
```

`version` is the project's own version. `ran` is the exact version of its
Ran SDK, as reported by `singularity --version`. The stable release is
`1.0.0`; edition labels such as `RnH26X3/NY` are not part of the pin. Commit
`ran.toml` with the project.

Previews are opt-in by exact version. For example, use
`ran = "1.0.1-alpha.1"` with an SDK labeled `1.0.1-alpha.1`. The suffixes
`-alpha`, `-beta`, and `-rc` can optionally end with a build number (e.g.
`-beta.2`). `1.0.1` requires a stable SDK; it does not match `1.0.1-alpha.1`
even if only the alpha has shipped. `singularity init` records the full
version of the SDK you invoke, including its preview suffix if any.

`check`, `emit-c`, `build`, and `run` look for `ran.toml` next to the selected
entry file (or `main.rn` for a project-directory argument). They do not search
parent directories. If a declared version differs from the installed SDK,
the launcher stops before invoking the compiler. Run the matching SDK's
`bin/singularity` directly, or set `SINGULARITY_SDK` to that SDK's directory
when using the checkout launcher. The launcher does not download or switch
SDKs automatically. Dependency versions are configured separately, as shown below.

`init` and projects with `ran.toml` need Python 3.11+ (`python3`) for TOML
parsing. Projects without a manifest have no new dependency or version check.

## Fetch project dependencies (preview)

Add an exact dependency to `ran.toml`:

```toml
[dependencies]
vector = { git = "https://github.com/example/ran-vector", version = "=0.2.0" }
```

Use your library's actual GitHub repository URL. The author puts the library
entry in `src/lib.rnc`, keeps any imported sources under `src/`, and publishes
Git tag `v0.2.0`. Preview dependencies work the same way: for example
`version = "=0.2.1-beta.1"` resolves the tag `v0.2.1-beta.1`. From the project directory:

```sh
singularity fetch
```

Then add `import "vendor/vector/lib.rnc";` to the project's entry source.
Commit `ran.toml` and `ran.lock`; `vendor/` can be generated again on a new
machine. `fetch` uses Git and Python 3.11+. It accepts direct dependencies
only and copies portable `.rn`, `.rh`, and `.rnc` source paths. It does not run
installation scripts, recurse into submodules, or install native libraries.
C libraries such as libcurl still need their normal system installation and
explicit FFI/linker flags.

`ran.lock` records the commit and a SHA-256 digest of the installed sources.
Subsequent fetches reuse an unchanged installation, or restore missing
sources using the locked commit, not the current position of the tag. If
that commit is no longer available upstream, fetching fails rather than
choosing another revision. Ordinary `check`, `emit-c`, `build`, and `run`
use local files and do not contact GitHub or refresh dependencies. Review
packages before compiling or running programs that use them.

Updates are explicit in this preview: change the manifest, move or remove
**only** the generated `vendor/<alias>` directories for the old lock, then
remove `ran.lock` and fetch again. Review the new lock before committing it.
There is no version-range resolution, registry, or automatic upgrade yet.
Do not run concurrent fetches in the same project directory.
