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

Set one signed local scale. The input must be finite and fit binary32. ScaleZ promotes a flat clip even at 1; X/Y return FVM_NOT_FOUND when no pose exists. The other columns and the homogeneous row are unchanged; a collapsed column can be restored using the retained direction.

Success synchronizes pose and affine XY, preserves live Matrix3D identity and requests redraw. Failure preserves the previous coefficients and scalar state. Promotion may invoke affine conversion callbacks before publication.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live context on the owner thread. |
| clip | Retained native clip in this context. |
| axis | `FVM_SCENE3D_AXIS_X`, `FVM_SCENE3D_AXIS_Y`, `FVM_SCENE3D_AXIS_Z`. |
| value | Scale (1 = 100%), finite binary32. |

- `FVM_OK`: operation completed.
- `FVM_NOT_FOUND`: 2D scalar, use the historical affine path.
- `FVM_INVALID_ARGUMENT`: invalid pointer, axis, owner, VM state or nonrepresentable result.
- `FVM_OUT_OF_MEMORY`: allocation failed; prior state retained.

## Example

```c
FVM_Result status = fvm_scene3d_clip_set_scale(context, clip,
    FVM_SCENE3D_AXIS_Z, 2.0);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)
