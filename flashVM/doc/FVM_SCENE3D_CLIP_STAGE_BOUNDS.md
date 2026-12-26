# fvm_scene3d_clip_stage_bounds

[Русский](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md) · [Clip guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_bounds/README.md)

## Purpose

Union the clip and descendant bounds in logical Stage pixels. Project each spatial node's local geometry envelopes separately using its nearest camera and live ancestry pose. A fully flat chain keeps the original double affine path.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_stage_bounds(FVM_Context *context, FVM_Object *clip, int stroke,
                                         FVM_PathBounds *out, int *has_geometry);
```

[Declaration](../include/flashvm/scene3d.h#L477) · [C ABI implementation](../src/capi/scene3d_bounds.cpp#L13) · [Native regression](../tests/avm2_scene3d_bounds.cpp)

FlashVM library; C89 ABI, C++98 core; since 0.2519. No graphics device required.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live owner context; owner thread. |
| clip | Retained same-context native clip/Stage. |
| stroke | 0 excludes stroke width; 1 includes its local envelope. |
| out, has_geometry | Non-null writable non-overlapping pointers; FVM_PathBounds and int. |

## Result and ownership

FVM_OK publishes bounds (x_min, y_min, x_max, y_max) and 1 for present visible geometry; absent or wholly hidden geometry publishes zeros and 0. FVM_INVALID_ARGUMENT denotes bad arguments, foreign object, invalid tree or an eye-plane crossing (not a finite envelope without clipping). FVM_OUT_OF_MEMORY and callback failures propagate without updating either output. A native GC barrier protects scene state across property reads; explicit callback side effects are not rolled back.

## Scope

Curved paths and tilted stroke envelopes are conservative: project the local AABB rather than exact rational-curve extrema. scrollRect retains the existing rectangle semantics. Hairlines, non-normal stroke modes, pixel hinting, Scale9, masks, effects and exact visible raster bounds are not certified. This is a geometry query, not depth-buffer occlusion.

[Numeric forward bound](FVM_SCENE3D_PROJECT_BOUNDS.md) · [AS3 API](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) · [Shape hit](FVM_SCENE3D_CLIP_HIT_SHAPE.md)
