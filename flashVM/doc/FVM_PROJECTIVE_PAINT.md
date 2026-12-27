# Projective paint C ABI

[Русский](FVM_PROJECTIVE_PAINT.ru.md) · [C89 tutorial](../examples/embedding/projective_paint/README.md) · [AS3 tutorial](../examples/actionscript/swf10_projective_paint/README.md)

[Public header](../include/flashvm/projective_paint.h) · [Inverse mapping](../src/capi/projective_paint.cpp) · [Independent test](../tests/projective_paint.cpp)

```c
FVM_Result fvm_projective_paint_map_prepare(
    const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device, double near_depth,
    FVM_ProjectivePaintMap *out);
FVM_Result fvm_projective_paint_map_sample(
    const FVM_ProjectivePaintMap *map, double x, double y,
    double *local_x, double *local_y);
FVM_Result fvm_path_draw_projective_bitmap(
    const FVM_Path *path, FVM_RasterSurface *target,
    const FVM_BitmapPaint *paint, const FVM_ProjectivePaintMap *map,
    int offset_x, int offset_y, int even_odd, int antialias);
FVM_Result fvm_path_draw_projective_gradient(
    const FVM_Path *path, FVM_RasterSurface *target,
    const FVM_Gradient *paint, const FVM_ProjectivePaintMap *map,
    int offset_x, int offset_y, int even_odd, unsigned spread,
    unsigned interpolation, double focal, int antialias);
```

## Map, path and paint

Prepare a numeric map from the same world/camera/device snapshots used by [projected fill geometry](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md). The map is a by-value inverse homogeneous transform, not a graphics resource. No allocation, VM, callbacks or JIT are required. The implementation normalizes the three rows together and computes a checked adjugate/determinant. Each point is evaluated with the inverse homography; positive depth must be at least near_depth. Local x/y are limited to ±1,000,000 pixels.

| Argument | Contract |
|---|---|
| world, camera, stage_to_device | Borrowed finite world, positive-focal camera and affine host snapshots. |
| near_depth | Finite, positive normalized homogeneous depth threshold. Use the same threshold for the path projection. |
| out, map | Prepared output/copy; no retained pointers. Do not edit coefficients. |
| x, y, local_x, local_y | Device point and distinct local outputs. Failure preserves outputs. |
| path | Already projected/clipped device-space path. For a replay tile translate it to target coordinates. |
| target | Borrowed RGBA surface, up to 4096 × 4096, with validated stride. |
| paint | Existing bitmap or gradient description. Its matrix maps source texture pixels or normalized gradient coordinates to local pixels, **not device pixels**. |
| offset_x, offset_y | Signed original-device origin of target; for a crop at (20, 10), pass 20, 10 and shift its path by (−20, −10). |
| even_odd, antialias | 0/1 fill rule and local AA selection. |
| spread, interpolation, focal | Existing [gradient](FOCAL_GRADIENTS.md) selectors, including focal radial sampling. |

## Results and limitations

Preparation returns [FVM_OK](../include/flashvm/flashvm.h#L44) for a finite noncollapsed map, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for a collapsed or numerically singular projection, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad input or nonrepresentable coefficients. Sampling returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for hidden/horizon/out-of-domain points, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for malformed values/pointers, [FVM_OK](../include/flashvm/flashvm.h#L44) on success.

Raster calls preserve existing affine style validation, premultiplication/filtering and coverage rules. An inverse point outside the visible domain is transparent; the center of the pixel is sampled before mask composition. Preparation failures preserve the target; headless builds return [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for raster calls but support the numeric API. The bitmap sampler stages source samples before target writes, preserving aliasing. Detached recording copies the map, style and pixels (or deferred source reference); affine-only cache shortcuts decline projective paints.

This implements ordinary SWF10 normal Stage path fills, including local normal-stroke coverage via [stroke outline](FVM_PATH_STROKE_OUTLINE.md), not screen-dependent strokes, BitmapData.draw's local basis, explicit UVT gradients or Stage3D. A projection policy and pixel-center sampling are not claims of complete physical Flash Player AA/near-plane equivalence.

DisplayObject.filters and cacheAsBitmap use the shared native effect state,
not an AVM1-prototype-dependent shadow property. Filter lists are copied
before publication and read back as detached arrays.

For inverse projections or masked sample domains use the [mapped-range C API](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md); hidden samples advance without PBJ execution or texture reads.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_BitmapPaint` | struct | [include/flashvm/bitmap_paint.h:10](../include/flashvm/bitmap_paint.h#L10) |
| `FVM_Gradient` | struct | [include/flashvm/gradient.h:48](../include/flashvm/gradient.h#L48) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:34](../src/capi/path_c.cpp#L34) |
| `fvm_path_draw_projective_bitmap` | function | [include/flashvm/projective_paint.h:53](../include/flashvm/projective_paint.h#L53) |
| `fvm_path_draw_projective_gradient` | function | [include/flashvm/projective_paint.h:58](../include/flashvm/projective_paint.h#L58) |
| `fvm_projective_paint_map_prepare` | function | [include/flashvm/projective_paint.h:33](../include/flashvm/projective_paint.h#L33) |
| `fvm_projective_paint_map_sample` | function | [include/flashvm/projective_paint.h:41](../include/flashvm/projective_paint.h#L41) |
| `FVM_ProjectivePaintMap` | struct | [include/flashvm/projective_paint.h:20](../include/flashvm/projective_paint.h#L20) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
