# Stage3D with automatic GPU selection

[Русский](STAGE3D_GLES.ru.md) · [Stage3D](AVM2_STAGE3D.md) · [3D lessons](../../ide/tutorials/flash-3d-start.md) · [R17](SWF13_3D_ROADMAP.md)

A baseline SWF 13 movie can submit indexed triangles to an OpenGL ES 3 driver. At the render boundary FlashVM tests the driver, keeps a private offscreen context and compiles the movie's validated AGAL pair into ESSL 3.00. The same movie can run without EGL. The VM owns the presentation image, so ordinary StageVideo, Stage3D and display list composition continues to work.

## Try it on your machine

From the repository root on Linux, build the diagnostic tool and two sample models. CMake 3.10 works with an out-of-tree build. This command uses the bundled Khronos declarations and loads driver entry points at runtime.

```sh
mkdir -p build-gles
cd build-gles
cmake ../flashVM -DFVM_BUILD_MODELIO=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_EXAMPLES=OFF -DFVM_ENABLE_STAGE3D_GLES=ON \
  -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/text-jit.defs"
cmake --build . --target flashvm_stage3d_probe
./flashvm_stage3d_probe
cmake --build . --target flashvm_tests_avm2_stage3d_models
ctest -V -R '^flashvm_tests_avm2_stage3d_models'
```

[flashvm_stage3d_probe](../tools/stage3d_probe.c) prints the backend, hardware classification, probed renderer name and status. Default mode accepts a working CPU fallback. Use `--require-gpu` on a machine expected to have hardware. Use `--allow-software-gl` for driver testing, including llvmpipe. These options are mutually exclusive. Exit codes are 0 for success, 1 for device failure or an unmet requirement and 2 for invalid usage. This tool opens and closes its own device. To inspect the running movie, query [renderer information](FVM_STAGE3D_RENDERER_INFO.md) in the host.

| Output | Meaning |
| --- | --- |
| backend=gles3, hardware=1 | The probe succeeded on a driver whose name did not match a known software renderer. Check the movie's draw counters too. |
| backend=cpu, hardware=0 | No suitable driver, software GL detected, explicit CPU selection or a CPU-only build. |
| backend=gles3, hardware=0 | Explicit software GL diagnostic. Useful for testing the full API on a build server. |

The probe recognizes known software names including llvmpipe, softpipe, SwiftShader and WARP. Renderer strings are driver reports. An unfamiliar software driver may evade this heuristic. A physical GPU test must confirm the adapter and the draw counts.

## Request the device from ActionScript

Install both listeners before requesting the context. Rebuild resources in the creation handler after loss. See the [context lesson](../../ide/tutorials/flash-3d-context.md) for a complete application.

```as3
var plane:Stage3D = stage.stage3Ds[0];
plane.addEventListener(Event.CONTEXT3D_CREATE, ready);
plane.addEventListener(ErrorEvent.ERROR, failed);
plane.requestContext3D(Context3DRenderMode.AUTO);

function ready(event:Event):void {
    var ctx:Context3D = plane.context3D;
    trace(ctx.driverInfo);
    ctx.configureBackBuffer(320, 240, 0, true);
    ctx.clear(0.06, 0.13, 0.20, 1);
    ctx.present();
}

function failed(event:ErrorEvent):void {
    trace(event.text);
}
```

A clear alone exercises the shared surface. To exercise indexed geometry, run the [sailboat and beacon](../../ide/tutorials/flash-3d-api-host.md) or the [AGAL lesson](../../ide/tutorials/flash-3d-agal.md). The IDE's [SWF 9 viewer](../../ide/tutorials/viewer-3d.md) projects into Graphics. The SWF 13 tests use those meshes with Context3D.

AUTO is the default. SOFTWARE bypasses the driver. [Matching profiles](AVM2_STAGE3D_PROFILE_MATCHING.md) require a positively classified hardware driver and select baseline or baselineConstrained in guest order. The existing opt-in Extended and Standard reference budgets retain CPU execution. [Host policy](FVM_STAGE3D_SET_RENDERER.md) is captured per request. A change between ordinary render modes can reuse the same Context3D, buffers and present serial. A lost generation discards its resources and rechecks the driver on recreation.

## What runs on the driver

1. [EGL discovery](../ports/gles/egl_runtime.cpp) tries a native or surfaceless display and, where available on Linux, enumerated adapters. It saves and restores the current thread's EGL API, context and surfaces. A separate [smoke draw](../ports/gles/egl_probe.cpp) compiles shaders, tests depth ordering and checks the pixel before admission.
2. [Common validation](../src/capi/graphics_draw.c) checks resource ownership, texture feedback, indices, vertex execution, clipping and covered bounds. The driver receives compact vertices, uint32 indices and the translated AGAL program. Host index 65535 stays usable. Vertex preflight consumes work once. A successful GLES batch charges a conservative fragment per bounding-box sample before publication. A CPU retry bills actual fragment work.
3. [GLES submission](../src/capi/gles/batch.cpp) supports single-sample RGBA8 back buffers and texture targets, D24S8 depth tests and writes, read-only stencil, winding and scissor, channel masks, factor blending, 2D filtering and mipmaps, and nearest cube samples. One linked shader pair is cached by source. Re-uploading to the same Program3D cannot reuse stale code.
4. [Readback](../src/capi/gles/target.cpp) copies color and any changed depth before publishing. Without packed depth readback, a second shader encodes D24 and preserves unchanged codes. Unsupported states and driver errors leave an intact source image for CPU rasterization. A failed EGL bind disables acceleration until reselection or recreation.

MSAA, multiple color attachments, half-float targets, stencil writes, straight-alpha source-over, linear cube filtering and domain-sensitive fragment operations such as division or normalization use the CPU. Driver float arithmetic and subpixel snapping can affect coverage and depth. The renderer does synchronous upload and readback per batch. It does not keep an entire frame on the GPU. Measure on target hardware before estimating any speedup.

## Platforms and verification

Linux uses libEGL.so.1 and libGLESv2.so.2. Android uses libEGL.so and libGLESv3.so. Windows accepts libEGL.dll and libGLESv2.dll in the application or system directory, for example a compatible ANGLE installation. The build downloads no driver. Disable probing with `-DFVM_ENABLE_STAGE3D_GLES=OFF`. Missing declarations or an unsupported platform select the CPU-only build.

Linux x64 with Mesa llvmpipe exercised the interpreter and JIT. Each 96 × 96 model was drawn in both face orders with identical bytes per backend. Against CPU the sailboat had zero color differences and the beacon had two on its silhouette. Maximum D24 difference at equal colors was 9 units. The [comparison](../tests/avm2_stage3d_models_compare.inc) permits at most eight adjacent edge differences and 32 D24 units on these two scenes. Physical Linux GPUs, Windows and Android require separate validation.

[Context preservation](../tests/graphics_gles_egl.cpp) · [Textures and rollback](../tests/graphics_gles_sampler.cpp) · [Depth and masks](../tests/graphics_gles_target.cpp) · [Limits](../../docs/LIMITS.md)
