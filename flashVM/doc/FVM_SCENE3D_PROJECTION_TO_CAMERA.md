# fvm_scene3d_projection_to_camera

[Русский](FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) · [Guide](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) · [C89 tutorial](../examples/embedding/scene3d_projection/README.md)

## Convert authored parameters to a numeric camera

Compute focal = (width/2)/tan(field_of_view × π/360) and round to binary32; copy center coordinates without transformation. This is the same arithmetic used by AS3 PerspectiveProjection.focalLength.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_projection_to_camera(const FVM_Scene3DProjection *projection,
                                                     double width, FVM_Scene3DCamera *out);
```

[Declaration](../include/flashvm/scene3d.h#L53) · [Implementation](../src/capi/scene3d_projection.cpp#L148)

FlashVM library, since 0.2514, C89 ABI; no graphics backend.

## Parameters

| Parameter | Contract |
|---|---|
| projection | Non-null borrowed record: angle in degrees (0,180), finite center_x/center_y in pixels. |
| width | Positive finite horizontal extent in pixels; no implicit Stage lookup. |
| out | Writable caller-owned [FVM_Scene3DCamera](../include/flashvm/scene3d.h#L29). |

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) writes the entire camera. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects null pointers, invalid parameters and a nonpositive, unrepresentable or underflowed binary32 focal length. Output is unchanged on failure.

## Ownership, threads and example

Context-free, allocation-free; no callbacks or GC. Example: angle 90, width 500, center (12,34) give focal 250 and the same center.

## See also

[projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) · [point projection](FVM_SCENE3D_PROJECT.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_projection_to_camera` | function | [include/flashvm/scene3d.h:53](../include/flashvm/scene3d.h#L53) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DProjection` | struct | [include/flashvm/scene3d.h:39](../include/flashvm/scene3d.h#L39) |
<!-- source-links:end -->
