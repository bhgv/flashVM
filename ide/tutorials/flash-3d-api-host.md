# Flash 3D API. Read pixels from C

![A 2 by 2 front buffer becomes sixteen bytes in row order](images/flash-3d-api-host.svg)

**Library.** Link flashvm. Include [stage.h](../../flashVM/include/flashvm/stage.h) and [stage3d.h](../../flashVM/include/flashvm/stage3d.h). Use the VM owner thread outside ActionScript, movie advance, import, rendering callbacks and garbage collection. Keep the borrowed context alive for each call.

## Synopsis

```c
FVM_Result fvm_stage_prepare_render(FVM_Context *context);
FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index,
                            FVM_GraphicsDeviceInfo *out);
FVM_Result fvm_stage3d_readback(FVM_Context *context, unsigned int index,
                                void *pixels, size_t capacity);
FVM_Result fvm_stage3d_lose(FVM_Context *context, unsigned int index);
```

Before a fresh render, [prepare](../../flashVM/doc/FVM_STAGE_PREPARE_RENDER.md) can run guest listeners and complete one queued creation across the planes. Propagate its errors. Subsequent info and readback calls do not enter the guest. The plane index starts at zero and must be below the [configured count](../../flashVM/doc/FVM_STAGE3D_CONFIGURE.md).

Initialize out.struct_size before requesting [info](../../flashVM/doc/FVM_STAGE3D_INFO.md). Dimensions are zero until configured. Recheck after replacement or resize. The caller owns the output structure and pixel storage. [Readback](../../flashVM/doc/FVM_STAGE3D_READBACK.md) copies width × height × 4 bytes, top row first, RGBA8 with straight alpha and no row padding. Capacity is in bytes. No pointer is retained. It reads the last presented plane before overlays. See [composition](../../flashVM/doc/FVM_STAGE3D_COMPOSITE.md) for layer order.

## Example

After a successful prepare for the [first red triangle](flash-3d-agal.md), this C90 check returns 1 for the expected size and first pixel, 0 otherwise. Its fixed array is used only after checking both dimensions.

```c
#include <flashvm/stage.h>
#include <flashvm/stage3d.h>
int first_red(FVM_Context *context)
{
    FVM_GraphicsDeviceInfo info;
    unsigned char rgba[16];
    info.struct_size = sizeof(info);
    if (fvm_stage3d_info(context, 0U, &info) != FVM_OK ||
        info.width != 2 || info.height != 2)
        return 0;
    if (fvm_stage3d_readback(context, 0U, rgba, sizeof(rgba)) != FVM_OK)
        return 0;
    return rgba[0] == 255 && rgba[1] == 0 &&
           rgba[2] == 0 && rgba[3] == 255;
}
```

## Which renderer handled drawTriangles?

Include [stage3d_renderer.h](../../flashVM/include/flashvm/stage3d_renderer.h). On the owner thread, before the AS3 request, call `fvm_stage3d_set_renderer(context, FVM_STAGE3D_AUTO)` and check for FVM_OK. AUTO is already the default. Choose FVM_STAGE3D_CPU for a reference frame or FVM_STAGE3D_ALLOW_SOFTWARE_GL to exercise GLES with a software driver. AS3 SOFTWARE always selects the CPU. Setting the policy leaves queued requests unchanged.

Once the context exists and control has returned to the host, take a snapshot of plane 0. This C function returns the query status and prints the counters on success.

```c
#include <flashvm/stage3d_renderer.h>
#include <stdio.h>
FVM_Result inspect_plane(FVM_Context *context)
{
    FVM_Stage3DRendererInfo info;
    FVM_Result result;
    info.struct_size = sizeof(info);
    result = fvm_stage3d_renderer_info(context, 0U, &info);
    if (result == FVM_OK)
    {
        printf("gles=%d hardware=%d renderer=%s status=%s\n",
            info.gles, info.hardware, info.renderer, info.status);
        printf("GLES=%lu CPU=%lu\n", info.gles_draws, info.cpu_draws);
    }
    return result;
}
```

Compare two snapshots of the same generation before and after drawing. An increase in gles_draws with hardware=1 indicates hardware GLES execution. With hardware=0 the same counter records software GLES. An increase in cpu_draws shows FlashVM rendered on the CPU. The renderer field can name a rejected software driver. Check status for the selection or last fallback reason. The query returns FVM_NOT_FOUND after loss. A new context starts with zero counters.

## Sailboat and beacon in one context

On Linux, run [the two-model test](../../flashVM/tests/avm2_stage3d_models.cpp) in a full checkout including the IDE directory. Use C and C++ compilers, CMake and Ninja. Start in the repository root. This test assembles a SWF 13 in memory without ASC or a window.

```sh
mkdir -p build-models
cd build-models
cmake -G Ninja ../flashVM -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_TESTS=ON -DFVM_ENABLE_STAGE3D_GLES=ON
cmake --build . --target flashvm_stage3d_probe
./flashvm_stage3d_probe
cmake --build . --target flashvm_tests_avm2_stage3d_models
ctest -V -R '^flashvm_tests_avm2_stage3d_models'
```

The [driver probe](../../flashVM/doc/STAGE3D_GLES.md) prints backend, hardware, renderer and status. To check a GPU machine, run `./flashvm_stage3d_probe --require-gpu`. It exits with 1 when no hardware driver is available. The command `./flashvm_stage3d_probe --allow-software-gl` admits software GLES too.

Compare the default AUTO run with `_software`, where the movie itself requests CPU drawing. In a GLES build, `_gles` also accepts software GL. It skips if no usable GLES provider exists. After two models and two traversal orders expect `GLES=4 CPU=0` with GLES or `GLES=0 CPU=4` with CPU rendering. Look up hardware in the same run to distinguish hardware from software GLES.

The host loads boat.obj.txt and beacon.obj.txt from flashVM/tests/fixtures/stage3d-models, calculates projected coordinates and supplies typed vectors. AVM2 code uploads the buffers and AGAL1 programs, draws and calls present. After garbage collection each scene is repeated with the triangle order reversed. Both orders must give identical colours across the entire 96 × 96 frame. The test also checks depth writes against coverage and probes specific pixels on the sail and tower.

## Results and recovery

FVM_OK means success. FVM_NOT_FOUND means a valid plane has no live context. FVM_INVALID_ARGUMENT covers invalid pointers, indices, phases, sizes or insufficient capacity. Readback returns FVM_ERROR for an unconfigured or lost device. Diagnose the status before inspecting bytes. See the [C bridge](../../flashVM/src/capi/stage3d_c.cpp).

The optional [loss notification](../../flashVM/doc/FVM_STAGE3D_LOSE.md) retires one device and schedules a fresh context. Drive a later prepare and let the movie [rebuild its resources](flash-3d-recover.md). Reading a plane does not request a new device.

[Previous](flash-3d-api-pipeline.md) · [Lessons](flash-3d-start.md) · [Русский](flash-3d-api-host.ru.md)
