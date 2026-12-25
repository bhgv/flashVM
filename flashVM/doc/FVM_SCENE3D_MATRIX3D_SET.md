# fvm_scene3d_matrix3d_set

[Русский](FVM_SCENE3D_MATRIX3D_SET.ru.md) · [Guide](SCENE3D_CLIP.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_matrix3d_set(FVM_Context *context, FVM_Object *matrix,
                                   const FVM_Scene3DMatrix *values);
```

[Declaration / Объявление](../include/flashvm/scene3d.h#L178) · [Implementation / Реализация](../src/capi/scene3d_clip_binding.cpp#L324)

C89 ABI since FlashVM 0.2511; no graphics backend required.

## Purpose

Copy all 16 binary32 column-major coefficients into a managed Matrix3D. A
detached object accepts arbitrary coefficients, including nonfinite data.
An attached object accepts finite coefficients only; synchronize the XY fallback
before publishing the payload. This is the common mutation barrier for both
AVM2 engines, including rawData, position and matrix mutators.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live owning context, owner thread. |
| matrix | Retained context-owned Matrix3D. |
| values | Readable 16-coefficient buffer, copied; XYZ translation in pixels. |

- FVM_OK: commit complete; request redraw if attached.
- FVM_INVALID_ARGUMENT: null/foreign/invalid object, lifecycle phase, invalid owner or nonfinite attached coefficients.
- FVM_OUT_OF_MEMORY: failure leaves coefficients and prior affine intact.

No guest callback or device wait. Input buffer remains caller-owned; the
managed Matrix3D and its optional owner are collected by the VM. The XY
fallback is not a projection. Scalar-to-matrix synchronization remains open.

## Example

```c
FVM_Scene3DMatrix pose;
if (fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_OK) {
    pose.values[12] += 10.0f;
    /* matrix is the retained live Matrix3D of clip. */
    fvm_scene3d_matrix3d_set(context, matrix, &pose);
}
```

[Live binding](FVM_SCENE3D_CLIP_BIND_MATRIX3D.md) ·
[Failure and GC test](../tests/avm2_scene3d_attachment.cpp)
