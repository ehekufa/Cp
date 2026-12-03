# Graphics in Ran: libraries and native adapters

The graphics path is split by responsibility. Reusable code such as color
validation, rasterization, clipping, and later draw lists can live in Ran.
Creating windows, presenting frames, and making driver calls still need the
platform APIs. The experimental adapters use the existing `unsafe extern
"C"` boundary; they do not add a C++ toolchain, a VM, or a dependency to
programs that don't use them.

## Pure Ran libraries

- [`color.rnc`](../include/graphics/color.rnc): `RGB` value, validation, and
  conversion to `0xRRGGBB`.
- [`canvas.rnc`](../include/graphics/canvas.rnc): clipped, half-open RGB
  rectangles in a caller-owned buffer. The library allocates no buffers;
  the caller controls storage and lifetime. Its current storage is an
  ordinary Ran `[i64]` with one component per cell, not a zero-copy GPU
  upload format or a throughput-oriented image library.

Both ship in the [SDK library](stdlib.md). Use `import "std:canvas";` or
`import "std:color";` directly, without copying the sources into your project.
To draw the example, run this from a directory where `ran-canvas.ppm` may be
created or overwritten:

```sh
./singularity bootstrap
bash tools/run-ran-canvas.sh build/singularity-sdk/bin/singularity
```

The PPM demo uses the existing filesystem runtime to save its bytes. The
rasterization itself does not use Raylib or another graphics library.

## Native API examples

| API | Current scope | Requirements |
| --- | --- | --- |
| Vulkan | Linux offscreen image clear and pixel readback | Vulkan headers, loader and driver supporting a host-visible linear RGB(A) image. Mesa's software driver can run it without physical GPU hardware. |
| Metal | macOS offscreen texture clear and pixel readback | Apple SDK and a usable Metal device (the adapter is a small Objective-C source file). |
| Raylib | Existing Cloudline window, input, audio, and rendering | Unchanged on Linux, Windows, and Android. |

```sh
# After ./singularity bootstrap on the relevant host:
bash tools/run-ran-gpu.sh build/singularity-sdk/bin/singularity vulkan
bash tools/run-ran-gpu.sh build/singularity-sdk/bin/singularity metal
```

The same Ran program chooses a color and checks the returned pixel on both
APIs. The adapter calls native driver APIs, waits for completion, and returns
an actual readback result, not a simulated success. Exit `77` means there is
no compatible device/driver; other nonzero codes fail the check. Vulkan's
headers and link search path can be overridden with `VULKAN_INCLUDE_DIR`
and `VULKAN_LIBRARY_DIR`. An alternate loader may also need `LD_LIBRARY_PATH`
explicitly set at run time.

These examples **do not** add Vulkan or Metal window presentation to
Cloudline, nor do they replace Raylib, shaders, mesh drawing, or a GUI
framework. The next step is a Ran-owned draw list for sprites or rectangles
with stable output in the software backend, then implement that same list on
one native windowed backend before promising several interchangeable renderers.
