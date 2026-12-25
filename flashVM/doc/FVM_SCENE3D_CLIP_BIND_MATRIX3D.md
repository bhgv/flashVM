# fvm_scene3d_clip_bind_matrix3d

[Русский](FVM_SCENE3D_CLIP_BIND_MATRIX3D.ru.md) · [Guide](SCENE3D_CLIP.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_bind_matrix3d(FVM_Context *context, FVM_Object *clip,
                                        FVM_Object *matrix);
```

[Declaration / Объявление](../include/flashvm/scene3d.h#L154) · [Implementation / Реализация](../src/capi/scene3d_clip_binding.cpp#L250)

C89 ABI since FlashVM 0.2511; no graphics backend required.

## Purpose

Attach the exact context-owned AVM2 Matrix3D to a native clip. Repeated
assignment to the same owner is allowed; attaching to another clip is rejected.
All coefficients must be finite. Synchronize unprojected XY and request redraw
after success. Both AVM2 engines call this ABI; no GPU or guest callback.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live owning context, called on its owner thread. |
| clip | Retained native clip in context. |
| matrix | Retained managed Matrix3D in context, not a numeric buffer. |

- FVM_OK: attachment committed; the previous matrix, if different, is detached.
- FVM_ERROR: already attached to another clip (#2189 in AS3).
- FVM_INVALID_ARGUMENT: invalid type/context, lifecycle phase or nonfinite data.
- FVM_OUT_OF_MEMORY: allocation failed; old attachment, affine and coefficients remain intact.

The reciprocal managed edges are traced by both collectors, including unreachable
cycles. Do not free either object manually. Pin borrowed native references
if they must survive a collection. Clear with the numeric set_pose or set_transform
API; AS3 null resets identity separately.

## Example

```c
/* matrix and clip are retained, context is live. */
FVM_Result status = fvm_scene3d_clip_bind_matrix3d(context, clip, matrix);
if (status == FVM_ERROR) {
    /* Use another Matrix3D or detach the previous owner first. */
}
```

[AS3 example](../examples/actionscript/swf10_spatial_tree/README.md) ·
[Failure and GC test](../tests/avm2_scene3d_attachment.cpp)
