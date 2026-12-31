# Stage3D with automatic GPU selection

[Русский](STAGE3D_GLES.ru.md) · [Stage3D](AVM2_STAGE3D.md) · [3D lessons](../../ide/tutorials/flash-3d-start.md) · [R17](SWF13_3D_ROADMAP.md)

A baseline SWF 13 movie can submit indexed triangles to an OpenGL ES 3 driver. At the render boundary FlashVM tests the driver, keeps a private offscreen context and compiles the movie's validated AGAL pair into ESSL 3.00. The same movie can run without EGL. The VM owns the presentation image, so ordinary StageVideo, Stage3D and display list composition continues to work.

For runtime player options and the C API see [renderer selection](STAGE3D_RUNTIME_RENDERERS.md).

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

When EGL exposes the current display device, the probe checks it for EGL_MESA_device_software. It also checks GL_RENDERER for known software names including llvmpipe, softpipe, SwiftShader and WARP. ANGLE and Android Emulator can forward calls to a physical adapter. An unfamiliar software driver without an explicit flag may evade this heuristic. AUTO skips shader compilation for a known software driver that cannot be selected. To test it use --allow-software-gl. Every candidate for hardware rendering must pass the draw probe. A physical GPU test must confirm the adapter and the draw counts.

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

AUTO is the default. SOFTWARE bypasses the driver. [Matching profiles](AVM2_STAGE3D_PROFILE_MATCHING.md) require a positively classified hardware driver and select baseline or baselineConstrained in guest order. The opt-in Extended budget stays CPU; Standard retains CPU by default and permits explicit diagnostic GLES (0.2962). [Host policy](FVM_STAGE3D_SET_RENDERER.md) is captured per request. A change between ordinary render modes can reuse the same Context3D, buffers and present serial. A lost generation discards its resources and rechecks the driver on recreation.

## What runs on the driver

1. [EGL discovery](../ports/gles/egl_runtime.cpp) tries a native or surfaceless display and, where available on Linux, enumerated adapters. It saves and restores the current thread's EGL API, context and surfaces. A separate [smoke draw](../ports/gles/egl_probe.cpp) compiles shaders, tests depth ordering and checks the pixel before admission.
2. [Common validation](../src/capi/graphics_draw.c) checks resource ownership, texture feedback, indices, vertex execution, clipping and covered bounds. The driver receives compact vertices, uint32 indices and the translated AGAL program. Host index 65535 stays usable. Vertex preflight consumes work once. A successful GLES batch charges a conservative fragment per bounding-box sample before publication. A CPU retry bills actual fragment work.
3. [GLES submission](../src/capi/gles/batch.cpp) supports single-sample RGBA8 back buffers and texture targets, D24S8 depth tests and writes, stencil tests and updates, winding and scissor, channel masks, factor blending, 2D filtering and mipmaps, and nearest cube samples. One linked shader pair is cached by source. Re-uploading to the same Program3D cannot reuse stale code.
4. [Readback](../src/capi/gles/target.cpp) copies color and any changed depth before publishing. Without packed depth readback, a second shader encodes D24 and preserves unchanged codes. Unsupported states and driver errors leave an intact source image for CPU rasterization. A failed EGL bind disables acceleration until reselection or recreation.

MSAA, half-float targets, straight-alpha source-over, linear cube filtering and domain-sensitive fragment operations such as division or normalization use the CPU. Driver float arithmetic and subpixel snapping can affect coverage and depth. The renderer does synchronous upload and readback per batch. It does not keep an entire frame on the GPU. Measure on target hardware before estimating any speedup.

[AGAL range checks](../src/capi/gles/shaders.cpp) run before every draw, including shader cache hits. For instance, changing a constant from 2 to 1e30 may overflow float in `mul ft0, fc1, fc1` before color saturation. If safe bounds cannot be established, the CPU checks intermediate results. Cube sampling needs at least one provably nonzero XYZ component after swizzling. Otherwise it uses the CPU. Fragment matrices, branches and explicit derivatives also use the CPU.

## Native RGBA8 MRT (0.2961)

The native [MRT API](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md) supports GLES for one to four single-sample RGBA8 color planes with common representable state and optional D24S8. Sparse AGAL2 outputs keep their exact locations; the adapter checks driver draw-buffer and attachment limits, stages every readback, and publishes only after all transfers and work accounting succeed. Half-float and MSAA remain CPU fallback; indexed overrides are described below. Standard/Extended guest profile admission is unchanged. The [driver regression](../tests/graphics_gles_mrt.cpp) passed on Mesa llvmpipe; no physical GPU was tested.

<a id="gles-indexed-mrt-02963"></a>
## v0.2963 — Indexed MRT state on GLES

In 0.2963 the [extended MRT API](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.md) applies independent RGBA8 blend factors and write masks to exact output locations, including sparse slots, if the live context advertises GLES 3.2, OES_draw_buffers_indexed or EXT_draw_buffers_indexed and every function of that family resolves. An incomplete dispatch or straight-alpha source-over selects reference CPU. Common state and portable D24/S8 encoding reset indexed state; unsupported transactions do not modify targets. The [regression](../tests/graphics_gles_mrt.cpp) checked independent masks, saturated addition, subsequent common draws, D24/S8 and rollback on Mesa llvmpipe. Physical GPU, half-float targets and MSAA remain open.

## Stencil masks and updates

For example, to mask a window, disable color writes and face culling, then draw the window shape with SET. Enable color writes and draw the contents with EQUAL. The first pass writes one to the low bit. The second keeps it. Use a D24S8 attachment and bind the geometry, program and attributes first.

```as3
ctx.clear(0, 0, 0, 1, 1, 0);
ctx.setDepthTest(false, "always");
ctx.setCulling("none");
ctx.setStencilReferenceValue(1, 1, 1);
ctx.setColorMask(false, false, false, false);
ctx.setStencilActions("frontAndBack", "always", "set", "keep", "keep");
ctx.drawTriangles(maskIndices);
ctx.setColorMask(true, true, true, true);
ctx.setStencilActions("frontAndBack", "equal", "keep", "keep", "keep");
ctx.drawTriangles(sceneIndices);
ctx.setStencilActions("frontAndBack", "always", "keep", "keep", "keep");
ctx.present();
```

[Per-face state](../src/capi/gles/pipeline.cpp) supports all eight S8 actions and separate read and write masks. FlashVM checks depth first. GLES checks stencil first. When both tests can fail, depth can sometimes pass and the failure actions differ, writable stencil uses the CPU. With depth NEVER, depth failure always wins.

GL_NV_read_depth_stencil returns D24 and S8 together. Otherwise writable stencil requires eight full-screen passes, one per bit, to assemble the value in the red channel of a temporary surface. This costs extra work on mobile GPUs. The pending color image is already stored separately. A failed transfer publishes none of the new planes.

## Platforms and verification

Linux uses libEGL.so.1 and libGLESv2.so.2. Android uses libEGL.so and libGLESv3.so. Windows accepts libEGL.dll and libGLESv2.dll in the application or system directory, for example a compatible ANGLE installation. The build downloads no driver. Disable probing with `-DFVM_ENABLE_STAGE3D_GLES=OFF`. Missing declarations or an unsupported platform select the CPU-only build.

Linux x64 with Mesa llvmpipe exercised the interpreter and JIT. Each 96 × 96 model was drawn in both face orders with identical bytes per backend. Against CPU the sailboat had zero color differences and the beacon had two on its silhouette. Maximum D24 difference at equal colors was 9 units. The [comparison](../tests/avm2_stage3d_models_compare.inc) permits at most eight adjacent edge differences and 32 D24 units on these two scenes. Physical Linux GPUs, Windows and Android require separate validation.

[Context preservation](../tests/graphics_gles_egl.cpp) · [Textures and rollback](../tests/graphics_gles_sampler.cpp) · [Depth and masks](../tests/graphics_gles_target.cpp) · [Limits](../../docs/LIMITS.md)

<a id="gles-half-mrt-02965"></a>
## v0.2965 — Finite half targets through GLES

Single-sample half color outputs can use GLES when the current context advertises `GL_EXT_color_buffer_float`, the total native-float host staging fits the device byte limit, and each half slot uses REPLACE with direct, fully initialized fragment constants (including swizzles). Other slots may use RGBA8 and the already supported indexed state. Each half plane is attached as a private RGBA32F image to keep binary32 values through rendering; readback is verified per pixel against the original or the final direct constant, then the common CPU packer converts to finite little-endian binary16 (ties to even, no saturation, masked words preserved). Enabled original negative zero, binary32 subnormal constants, out-of-range values, computed outputs, flow/derivatives, half blends, MSAA, missing driver support, or any failed transfer select the CPU. If oc0 is half, a private RGBA8 attachment is used for the portable D24/S8 encoder after color readback. All planes remain transactional. No guest profile or public ABI change. The [regression](../tests/graphics_gles_half_mrt.cpp) checked mixed sparse MRT, masked signed zero, scissored coverage, ties, finite range, underflow, single-target MRT, fallback and atomic overflow on Mesa llvmpipe; physical GPU tests remain open. General half shading and blending remain CPU.
