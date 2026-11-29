# C+ 3D host (Raylib desktop + GLES Android)

C+ keeps the same scene commands on both hosts. Android sends validated scene records to the existing OpenGL ES 3 renderer; the desktop host feeds the very same C+ runtime output to Raylib 5.5. Raylib is vendored under `third_party/raylib` (upstream license included), so building the host does not fetch dependencies.

## C+ scene API

```cplus
fn main() {
    scene3d(8, 6, 8);                 // integer grid, maximum 4096 cells
    box3d(3, 2, 3, 1, 1, 1, 0x35d07f); // x, y, z, width, height, depth, RGB
    camera3d(3, 2, 3, 0);             // first-person position and yaw in degrees (Raylib host)
    Joystick(160, 720, 112, "move"); // normalized X/Y, dp diameter, purpose/id
    let move_x = joystick_x("move");
    let move_y = joystick_y("move");
    if (joystick_active("move")) {
        if (move_x > 30) { /* move right */ }
    }
    if (button("restart", "Restart")) { /* update game state */ }
    if (tick()) { /* one automatic simulation step */ }
}
```

`scene3d(width, height, depth)` starts a bounded scene; `box3d(...)` emits a solid RGB box within those dimensions. A call replaces the previous frame's geometry, so draw the full scene every run. `camera3d(x, y, z, yaw)` selects a first-person camera for the desktop Raylib host; yaw is in degrees (0 faces +Z, 90 faces +X). `tick()` is a hidden host event (not a visible button) emitted on an 800 ms cadence by the 3D hosts. Globals persist between button/tick events. `Joystick(x, y, size, "purpose")` adds a touch/mouse stick positioned by normalized center coordinates X/Y in the 0..1000 viewport range; `joystick_x("purpose")` and `joystick_y("purpose")` return -100..100 axes, and `joystick_active(...)` reports contact. The string is a unique control purpose/id. `examples/capsule_shooter.cp` is now a compact first-person arena sample with a movement stick, a view-turn stick, jump/fire buttons, and a pursuing enemy. The `camera3d` command is currently implemented by the Raylib desktop host only; the Android GLES renderer and Android source are intentionally unchanged.

Coordinates use an integer grid with positive X, Y, and Z. RGB colors are `0xRRGGBB`; dimensions and boxes are validated before rendering. Scene volume is capped at 4096 cells and a frame at 1024 boxes.

## Build and run desktop Raylib host

Build the C+ shared library first (Rust toolchain required):

```sh
cargo build --release --lib
cmake -S desktop -B build/raylib -DCMAKE_BUILD_TYPE=Release \
  -DCPLUS_LIBRARY="$PWD/target/release/libcplus.so"
cmake --build build/raylib --parallel
./build/raylib/cplus-raylib examples/capsule_shooter.cp
```

Use `target/release/libcplus.dylib` on macOS. Linux desktop builds need the usual X11/OpenGL development headers for Raylib's GLFW backend. In a `camera3d` game, drag the left stick to move, the right stick to turn, and click the compact JUMP/FIRE buttons; right-drag orbit and wheel zoom remain available for the older orbit-camera samples. The host resolves all gameplay state through the same C ABI used by Android. It renders the 3D scene first, then draws the cgui-backed 2D overlay through a Raylib desktop renderer in the same window/context; the app's Android `cgui_gl.c` and Java/JNI path are not changed. The desktop overlay reuses cgui's widget tree/buttons/status model, while Raylib remains responsible for desktop-specific OpenGL state, hit testing, and joystick rendering; it does not compile the Android GLES/JNI renderer source directly.

Android does not include or link Raylib. Its existing EGL/GLES3 surface and touch UI remain in place, with `scene3d`/`box3d` translated into an isometric GLES scene, touch buttons, and touch joysticks. This avoids bringing desktop windowing/audio dependencies into the APK.
