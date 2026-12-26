# fvm_scene3d_clip_get_scale

[Русский](FVM_SCENE3D_CLIP_GET_SCALE.ru.md) · [Guide](SCENE3D_CLIP.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_scale(FVM_Context *context, FVM_Object *clip,
                                           unsigned int axis, double *out);
```

[Declaration](../include/flashvm/scene3d.h#L223) · [Implementation](../src/capi/scene3d_clip_binding.cpp#L585)

C89 ABI since 0.2513. Common path for interpreter, JIT and C host.

## Purpose

Read one signed local scale. 1 means 100%. A flat clip returns 1 for Z without promotion; X/Y return FVM_NOT_FOUND for the existing affine path.

Reading does not create a live attachment, request redraw or execute guest code.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live context on the owner thread. |
| clip | Retained native clip in this context. |
| axis | `FVM_SCENE3D_AXIS_X`, `FVM_SCENE3D_AXIS_Y`, `FVM_SCENE3D_AXIS_Z`. |
| out | Writable double; unchanged on failure. |

- `FVM_OK`: operation completed.
- `FVM_NOT_FOUND`: 2D scalar, use the historical affine path.
- `FVM_INVALID_ARGUMENT`: invalid pointer, axis, owner, VM state.
- `FVM_OUT_OF_MEMORY`: allocation failed; prior state retained.

## Example

```c
double value;
FVM_Result status = fvm_scene3d_clip_get_scale(context, clip,
    FVM_SCENE3D_AXIS_Z, &value);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)
