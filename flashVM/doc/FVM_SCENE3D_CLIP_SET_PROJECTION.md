# fvm_scene3d_clip_set_projection

[Русский](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [Guide](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) · [C89 tutorial](../examples/embedding/scene3d_projection/README.md)

## Set or clear a local camera

Validate then copy a complete camera into the managed clip state. No input pointer is stored. NULL clears an ordinary clip or restores the implicit default of Stage/document root. Successful publication requests redraw, but the rasterizer still uses affine geometry.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_projection(FVM_Context *context, FVM_Object *clip,
                                                   const FVM_Scene3DProjection *projection);
```

[Declaration](../include/flashvm/scene3d.h#L299) · [Implementation](../src/capi/scene3d_projection.cpp#L220)

FlashVM library, since 0.2514, C89 ABI; no graphics backend.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live context, owner thread only. |
| clip | Retained native clip or Stage in context. |
| projection | Borrowed finite settings or NULL to clear/reset. |

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes the complete snapshot. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects invalid/foreign target or invalid camera. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) preserves the previous camera and pending redraw state. No partial assignment.

## Ownership, threads and example

Caller retains clip until return, then releases its own input whenever needed. Native barrier; no guest callback. Example: set center, change caller storage, read the unchanged stored center.

## See also

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) · [point projection](FVM_SCENE3D_PROJECT.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../include/flashvm/scene3d.h#L315) |
| `FVM_Scene3DProjection` | struct | [include/flashvm/scene3d.h:39](../include/flashvm/scene3d.h#L39) |
<!-- source-links:end -->
