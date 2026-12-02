# Ran / Singularity — release checklist

For the December 10 release, prefer a small tested compiler and complete
native downloads to new language features. Treat `.rnc` and Amber as explicit
opt-ins. Do not change ordinary array ownership or add hot reload on the
release branch; those are separate changes with compatibility costs.

## 1. Build a complete candidate

Use a **fresh full** cross-platform workflow run for the intended `main`
commit (not a job-only rerun). Wait for all jobs, including **Validate
complete release candidate**, then download `ran-release-candidate`. Its
contents are ready to attach individually to a GitHub release; do not upload
the enclosing Actions ZIP. `COMMIT.txt` identifies the tested commit. Run
`sha256sum -c SHA256SUMS` from the extracted candidate on Linux, or
`shasum -a 256 -c SHA256SUMS` on macOS. The staging job does not publish a tag
or a release.

| Want to… | File |
| --- | --- |
| Play Cloudline on Windows x86-64 | `cloudline-windows-x64.tar.gz` |
| Play Cloudline on Linux x86-64 | `cloudline-linux-x64.tar.gz` |
| Test Cloudline on Android | `cloudline-android-debug.apk` |
| Use just the compiler | `singularity-sdk-{linux-x64,windows-x64,macos}.tar.gz` |
| Run the Android console demo | `singularity-android-aot-debug.apk` |
| Install editor highlighting | `ran-lang.vsix` |

Cloudline desktop archives include the SDK. The macOS archive is **SDK
only**. Both Android packages are debug-signed sideload builds, not Play
Store uploads. There is no claim of macOS Cloudline support or release-signed
Android packages in this candidate. The existing Linux/Windows size gate
applies to the unpacked game and SDK, not the compressed download.

## 2. Start from a download, not a checkout

- **Cloudline desktop:** extract the archive. Enter `cloudline-release/game`
  and run `./cloudline` on Linux or `cloudline.exe` on Windows. Keep assets
  and the program together. The Linux game needs a desktop with OpenGL/X11.
  Try moving and jumping in both Skybound and Lantern Run.
- **Cloudline Android:** install `cloudline-android-debug.apk`, open the game,
  test the stick, separate jump button and world switch. CI exercises these on
  an emulator; a physical arm64 test should be recorded separately.
- **Singularity SDK:** extract the SDK and run `bin/singularity --version`
  (use Git Bash and MinGW GCC on Windows; install a C11 compiler on Linux or
  macOS). Save the source below as `hello.rn`, then run
  `./singularity-sdk/bin/singularity run hello.rn` from the extraction
  directory. Expected output: `42`.

```ran
fn main() {
    print(6 * 7);
}
```

## 3. Freeze, test, and publish

- Freeze CLI and syntax at the candidate. Document known limits, including
  `frozen [i64]` being the only Amber data type and `.rnc` classes being value
  types with statically resolved methods.
- Require byte-identical self-hosting, the Amber/fuse and `.rnc` regression
  tests, and successful platform CI on the exact release commit. Rebuild if
  a release blocker changes the commit.
- Prepare a draft GitHub release on that commit. Upload the normalized files
  and checksum manifest, label debug Android packages as such, review the
  notes, and verify each asset opens from the Releases page. Publish only
  after this review; Actions artifacts are temporary, not release links.

A small follow-up before the freeze, if time permits: report the offending
cell index when a `fuse` knows it. Do not claim “instant builds”; publish
measurements with machine, workload, and whether the measurement includes
native C compilation.
