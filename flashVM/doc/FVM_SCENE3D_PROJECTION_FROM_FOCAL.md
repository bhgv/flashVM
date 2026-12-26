# fvm_scene3d_projection_from_focal

[Русский](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) · [Guide](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) · [C89 tutorial](../examples/embedding/scene3d_projection/README.md)

## Convert focal length to horizontal field of view

Compute angle = atan2(width/2,focal) × 360/π in degrees. No camera or clip is changed. The result is a double; conversion back through projection_to_camera rounds the focal length.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_projection_from_focal(double width, double focal, double *out);
```

[Declaration](../include/flashvm/scene3d.h#L61) · [Implementation](../src/capi/scene3d_projection.cpp#L174)

FlashVM library, since 0.2514, C89 ABI; no graphics backend.

## Parameters

| Parameter | Contract |
|---|---|
| width | Positive finite surface width in pixels. |
| focal | Positive finite focal distance in pixels. |
| out | Writable double for angle. |

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) writes degrees. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects null out, invalid inputs or an angle outside (0,180); out is unchanged.

## Ownership, threads and example

Context-free, allocation-free; no callback or GC. Example: width 500, focal 250 produce 90 degrees.

## See also

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) · [point projection](FVM_SCENE3D_PROJECT.md).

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
| `fvm_scene3d_projection_from_focal` | function | [include/flashvm/scene3d.h:61](../include/flashvm/scene3d.h#L61) |
<!-- source-links:end -->
