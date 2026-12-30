# fvm_stage3d_renderer_info

[Русский](FVM_STAGE3D_RENDERER_INFO.ru.md) · [Driver probe](STAGE3D_GLES.md) · [Set policy](FVM_STAGE3D_SET_RENDERER.md)

Read a snapshot of the active renderer, selection reason and per-generation counters. Compare two snapshots of the same plane and generation to see which path rasterized a batch.

```c
#include <flashvm/stage3d_renderer.h>
FVM_Result fvm_stage3d_renderer_info(FVM_Context *context, unsigned int index,
    FVM_Stage3DRendererInfo *out);
```

Link flashvm. Use the owner thread outside script, loading, GC or teardown. The function does no GPU synchronization, allocation or guest execution.

- context is a borrowed live VM context.
- index counts from zero to one below the [configured plane count](FVM_STAGE3D_CONFIGURE.md).
- out is caller-owned writable storage. Set struct_size to sizeof(*out). Success copies all fields. No borrowed pointers survive the call.

[FVM_OK](../include/flashvm/flashvm.h#L44) returns a snapshot. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means the plane has no current Context3D. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid pointers, size, index or execution phase. Failure preserves the entire output.

## Interpret the fields

policy records the effective request. gles indicates an attached GLES context. hardware is 1 only for a verified driver classified as hardware. renderer records the probed GL name even for rejected software. It is empty if no name was available. status gives a selection or fallback diagnostic. Each string holds up to 159 bytes and a terminating zero.

gles_draws and cpu_draws count completed raster batches, before later resolve, upload or present. Both saturate at ULONG_MAX. A clear does not count. A change of rendering policy on the same live device preserves totals. A new generation starts at zero. Use [device info](FVM_STAGE3D_INFO.md) to track presentation independently.

```c
#include <stdio.h>
FVM_Result log_plane(FVM_Context *vm)
{
    FVM_Stage3DRendererInfo info;
    FVM_Result rc;
    info.struct_size = sizeof(info);
    rc = fvm_stage3d_renderer_info(vm, 0, &info);
    if (rc == FVM_OK)
    {
        printf("driver=%s hardware=%d GLES=%lu CPU=%lu %s\n",
            info.renderer, info.hardware, info.gles_draws, info.cpu_draws, info.status);
    }
    return rc;
}
```

[Declaration](../include/flashvm/stage3d_renderer.h) · [Implementation](../src/capi/stage3d_c.cpp) · [Counters](../src/capi/graphics_draw.c) · [Example](../../ide/tutorials/flash-3d-api-host.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_renderer_info` | function | [include/flashvm/stage3d_renderer.h:47](../include/flashvm/stage3d_renderer.h#L47) |
| `FVM_Stage3DRendererInfo` | struct | [include/flashvm/stage3d_renderer.h:23](../include/flashvm/stage3d_renderer.h#L23) |
<!-- source-links:end -->
