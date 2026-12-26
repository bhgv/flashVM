# fvm_scene3d_clip_stage_to_local

[Русский](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md) · [Spatial geometry](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) · [C89 tutorial](../examples/embedding/scene3d_input/README.md)

Map a Stage point into local pixels of a native clip. For a spatial ancestry, use the common world/camera snapshot and intersect its ray with local z=0. A fully flat chain uses the original double-precision input arithmetic order.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_stage_to_local(FVM_Context *context, FVM_Object *clip,
                                           double x, double y, double *out_x, double *out_y);
```

[Declaration](../include/flashvm/scene3d.h#L536) · [Implementation](../src/capi/scene3d_input.cpp#L27) · [Native regression](../tests/avm2_scene3d_hit.cpp)

| Parameter | Contract |
|---|---|
| context, clip | Live owner context and retained clip; owner thread. |
| x, y | Finite logical Stage pixels. |
| out_x, out_y | Distinct non-null writable double pointers. |

FVM_OK writes two finite coordinates. FVM_NOT_FOUND denotes a hidden, collapsed or numerically unsafe inverse intersection. FVM_INVALID_ARGUMENT denotes bad arguments/owner/state. Other errors propagate. Outputs remain unchanged on failure. Property reads may invoke callbacks; a native barrier protects GC state. Pointers are not retained.

For MouseEvent the AS3 adapter maps NOT_FOUND to NaN. This function does not apply masks or pick a target; it is coordinate geometry.

[Own shape query](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) · [AS3 input](AVM2_SPATIAL_INPUT.md)
