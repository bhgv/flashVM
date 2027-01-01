# fvm_stage3d_mesh_renderer_info

[BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md)

[Русский](FVM_STAGE3D_MESH_RENDERER_INFO.ru.md) · [API](API_INDEX.md) · [Stage3D](STAGE3D_RUNTIME_RENDERERS.md)

Read the renderer used by [BitmapData.drawMesh3D](AVM2_BITMAPDATA_DRAW_MESH_3D.md) / [BitmapData.drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.md) in this VM, including the IDE viewer. This device has no Stage3D plane number. For an ordinary Context3D use [fvm_stage3d_renderer_info](FVM_STAGE3D_RENDERER_INFO.md).

```c
#include <flashvm/stage3d_renderer.h>
FVM_Result fvm_stage3d_mesh_renderer_info(FVM_Context *context,
                                         FVM_Stage3DRendererInfo *out);
```

Link `flashvm`. Borrow a live `context` on its idle owner thread outside script, loading, GC and teardown. Supply writable storage `out` with `struct_size = sizeof(*out)`. The call copies a snapshot without probing or waiting for the GPU. It does not allocate or retain pointers.

- [`FVM_OK`](../include/flashvm/flashvm.h#L44) copies the active policy, GLES and hardware flags, renderer and status (each up to 159 bytes plus NUL) and completed batch counters. Compare `cpu_draws` and `gles_draws` before and after a redraw. They survive policy changes and saturate at ULONG_MAX.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) means the private device has not been allocated yet.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) indicates a bad argument, size or execution phase. Every failure preserves the output.

[Change the default](FVM_STAGE3D_SET_RENDERER.md) before the next mesh draw. Reading diagnostics neither requests a draw nor applies a pending policy.

## Example

```c
#include <stdio.h>
#include <flashvm/stage3d_renderer.h>

FVM_Result log_mesh(FVM_Context *vm)
{
    FVM_Stage3DRendererInfo info;
    FVM_Result rc;
    info.struct_size = sizeof(info);
    rc = fvm_stage3d_mesh_renderer_info(vm, &info);
    if (rc == FVM_OK)
    {
        printf("%s GLES=%lu CPU=%lu %s\n", info.renderer,
               info.gles_draws, info.cpu_draws, info.status);
    }
    return rc;
}
```

[Implementation](../src/capi/stage3d_c.cpp) · [Live switch test](../tests/avm2_viewer3d.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_mesh_renderer_info` | function | [include/flashvm/stage3d_renderer.h:72](../include/flashvm/stage3d_renderer.h#L72) |
| `fvm_stage3d_renderer_info` | function | [include/flashvm/stage3d_renderer.h:47](../include/flashvm/stage3d_renderer.h#L47) |
| `FVM_Stage3DRendererInfo` | struct | [include/flashvm/stage3d_renderer.h:23](../include/flashvm/stage3d_renderer.h#L23) |
<!-- source-links:end -->
