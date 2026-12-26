# fvm_scene3d_clip_get_translation

[Русский](FVM_SCENE3D_CLIP_GET_TRANSLATION.ru.md) · [Guide](SCENE3D_CLIP.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_translation(FVM_Context *context, FVM_Object *clip,
                                         unsigned int axis, double *out);
```

[Declaration](../include/flashvm/scene3d.h#L199) · [Implementation](../src/capi/scene3d_clip.cpp#L143)

C89 ABI since 0.2512. Shared by interpreter, JIT and C host.

## Purpose

Read a local translation component in pixels from the authored spatial pose. Without a pose, Z returns zero without promoting the clip and X/Y return FVM_NOT_FOUND for the existing 2D path.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live context on the owner thread. |
| clip | Retained native clip in this context. |
| axis | FVM_SCENE3D_AXIS_X, FVM_SCENE3D_AXIS_Y or FVM_SCENE3D_AXIS_Z. |
| out | Writable double; unchanged on failure. |

- FVM_OK: result copied to out.
- FVM_NOT_FOUND: X/Y and no local spatial pose; use the existing affine path.
- FVM_INVALID_ARGUMENT: invalid pointer, axis, type, context or lifecycle phase.
- FVM_OUT_OF_MEMORY: internal lookup allocation failed; output remains unchanged.

Reading neither materializes an attachment nor requests a redraw; it does not project the point.

## Example

```c
double z;
FVM_Result status = fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_Z, &z);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3 properties](AVM2_DISPLAYOBJECT_Z.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)
