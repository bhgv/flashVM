# fvm_scene3d_clip_set_scale

[Русский](FVM_SCENE3D_CLIP_SET_SCALE.ru.md) · [Guide](SCENE3D_CLIP.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_scale(FVM_Context *context, FVM_Object *clip,
                                           unsigned int axis, double value);
```

[Declaration](../include/flashvm/scene3d.h#L233) · [Implementation](../src/capi/scene3d_clip_binding.cpp#L593)

C89 ABI since 0.2513. Common path for interpreter, JIT and C host.

## Purpose

Set one signed local scale. The input must be finite and fit binary32. ScaleZ promotes a flat clip even at 1; X/Y return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) when no pose exists. The other columns and the homogeneous row are unchanged; a collapsed column can be restored using the retained direction.

Success synchronizes pose and affine XY, preserves live Matrix3D identity and requests redraw. Failure preserves the previous coefficients and scalar state. Promotion may invoke affine conversion callbacks before publication.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live context on the owner thread. |
| clip | Retained native clip in this context. |
| axis | [`FVM_SCENE3D_AXIS_X`](../include/flashvm/scene3d.h#L186), [`FVM_SCENE3D_AXIS_Y`](../include/flashvm/scene3d.h#L187), [`FVM_SCENE3D_AXIS_Z`](../include/flashvm/scene3d.h#L188). |
| value | Scale (1 = 100%), finite binary32. |

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): operation completed.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): 2D scalar, use the historical affine path.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid pointer, axis, owner, VM state or nonrepresentable result.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): allocation failed; prior state retained.

## Example

```c
FVM_Result status = fvm_scene3d_clip_set_scale(context, clip,
    FVM_SCENE3D_AXIS_Z, 2.0);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SCENE3D_AXIS_X` | enum constant | [include/flashvm/scene3d.h:186](../include/flashvm/scene3d.h#L186) |
| `FVM_SCENE3D_AXIS_Y` | enum constant | [include/flashvm/scene3d.h:187](../include/flashvm/scene3d.h#L187) |
| `FVM_SCENE3D_AXIS_Z` | enum constant | [include/flashvm/scene3d.h:188](../include/flashvm/scene3d.h#L188) |
| `fvm_scene3d_clip_set_scale` | function | [include/flashvm/scene3d.h:233](../include/flashvm/scene3d.h#L233) |
<!-- source-links:end -->
