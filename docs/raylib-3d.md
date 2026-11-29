# C+ 3D host (Raylib desktop + GLES Android)

C+ keeps the same scene commands on both hosts. Android sends validated scene records to the existing OpenGL ES 3 renderer; the desktop host feeds the very same C+ runtime output to Raylib 5.5. Raylib is vendored under `third_party/raylib` (upstream license included), so building the host does not fetch dependencies.

## C+ scene API

```cplus
fn main() {
    scene3d(8, 6, 8);                 // integer grid, maximum 4096 cells
    box3d(3, 2, 3, 1, 1, 1, 0x35d07f); // x, y, z, width, height, depth, RGB
    if (button("restart", "Restart")) { /* update game state */ }
    if (tick()) { /* one automatic simulation step */ }
}
```

`scene3d(width, height, depth)` starts a bounded scene; `box3d(...)` emits a solid RGB box within those dimensions. A call replaces the previous frame's geometry, so draw the full scene every run. `tick()` is a hidden host event (not a visible button) emitted on a 800 ms cadence by the 3D hosts. Globals persist between button/tick events. The `examples/snake_3d.cp` sample demonstrates a complete 3-axis game, six direction controls, collision checks, food, score, and restart.

Coordinates use an integer grid with positive X, Y, and Z. RGB colors are `0xRRGGBB`; dimensions and boxes are validated before rendering. Scene volume is capped at 4096 cells and a frame at 1024 boxes.

## Build and run desktop Raylib host

Build the C+ shared library first (Rust toolchain required):

```sh
cargo build --release --lib
cmake -S desktop -B build/raylib -DCMAKE_BUILD_TYPE=Release \
  -DCPLUS_LIBRARY="$PWD/target/release/libcplus.so"
cmake --build build/raylib --parallel
./build/raylib/cplus-raylib examples/snake_3d.cp
```

Use `target/release/libcplus.dylib` on macOS. Linux desktop builds need the usual X11/OpenGL development headers for Raylib's GLFW backend. Right-drag to orbit, wheel to zoom, WASD/QE to move along the six axes, or click the C+ buttons. The host resolves all gameplay state through the same C ABI used by Android; rendering/input stay host-specific.

Android does not include or link Raylib. Its existing EGL/GLES3 surface and touch UI remain in place, with `scene3d`/`box3d` translated into an isometric GLES scene and touch controls. This avoids bringing desktop windowing/audio dependencies into the APK.
