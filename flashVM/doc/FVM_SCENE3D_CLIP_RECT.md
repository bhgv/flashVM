# fvm_scene3d_clip_rect

[Русский](FVM_SCENE3D_CLIP_RECT.ru.md) · [Numeric guide](SCENE3D_MATH.md) · [C89 tutorial](../examples/embedding/scene3d_clip_rect/README.md)

## Purpose

Clip a local z=0 rectangle against positive homogeneous depth and four logical Stage edges before perspective division. Linear inequalities in the local plane preserve a convex polygon and local winding. Each output carries local and Stage coordinates and depth for subsequent perspective-correct interpolation.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_rect(const FVM_Scene3DMatrix *world,
                                 const FVM_Scene3DCamera *camera,
                                 const FVM_PathBounds *local,
                                 const FVM_PathBounds *viewport, double near_depth,
                                 FVM_Scene3DClippedRect *out);
```

[Declaration](../include/flashvm/scene3d.h#L511) · [C ABI implementation](../src/capi/scene3d.cpp#L212) · [Native regression](../tests/avm2_scene3d_clip_rect.cpp)

C89 ABI, C++98 core. No context, dynamic allocation, GC, callbacks or graphics device required.

## Parameters

| Parameter | Contract |
|---|---|
| world | Finite column-major 4×4 matrix; need not be invertible. |
| camera | Finite center and positive focal length. |
| local | Ordered finite local rectangle; zero width/height allowed. |
| viewport | Closed finite Stage edges; positive width and height. |
| near_depth | Positive threshold in units of W + Z/focal (not pixels). |
| out | Non-null writable FVM_Scene3DClippedRect. |

## Result

FVM_OK: count in 0..FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES (9); zero denotes empty polygon. Vertices follow the perimeter with original local winding. A degenerate plane can have zero projected area; a degenerate local rectangle can produce fewer than three vertices. stage_x and stage_y are within viewport. Roundoff-sized excursions outside an edge are clamped. FVM_INVALID_ARGUMENT denotes bad inputs or numerically unsafe intersections; all of out is unchanged.

## Math and scope

Five Sutherland-Hodgman clipping passes apply d >= near_depth, X - left*d >= 0, right*d - X >= 0, Y - top*d >= 0 and bottom*d - Y >= 0. Here d=W+Z/focal; X and Y are projection numerators. Division occurs only after clipping. This is a building block for bounded rectangle rendering, not completed curve/triangle/texture/mask rasterization. The caller selects near_depth; Flash Player eye-boundary equivalence is not asserted.

[Unclipped bounds](FVM_SCENE3D_PROJECT_BOUNDS.md) · [Point projection](FVM_SCENE3D_PROJECT.md)
