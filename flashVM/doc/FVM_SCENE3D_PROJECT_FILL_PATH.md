# fvm_scene3d_project_fill_path

[Русский](FVM_SCENE3D_PROJECT_FILL_PATH.ru.md) · [Numeric guide](SCENE3D_MATH.md) · [C89 tutorial](../examples/embedding/scene3d_path/README.md)

## Purpose

Project filled vector contours on the local z=0 plane, including quadratic and cubic Bezier segments. Clip in homogeneous local coordinates before division by depth; return an independently owned Stage-space path of straight edges, suitable for the existing path fill and mask API.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project_fill_path(const FVM_Scene3DMatrix *world,
                                         const FVM_Scene3DCamera *camera,
                                         const FVM_Path *local,
                                         const FVM_PathBounds *viewport,
                                         double near_depth, double tolerance,
                                         unsigned long max_work, FVM_Path **out);
```

[Declaration](../include/flashvm/scene3d.h#L565) · [C ABI implementation](../src/capi/scene3d.cpp#L233) · [Geometry implementation](../src/avm2/scene3d_path.cpp#L419) · [Native regression](../tests/avm2_scene3d_path.cpp)

C89 ABI, C++98 core. Does not require a VM context, graphics device or GC. Uses dynamic memory for temporary contours and the result.

## Parameters

| Parameter | Contract |
|---|---|
| world | Finite column-major local-to-world matrix, including homogeneous W. |
| camera | Finite center and positive focal length. |
| local | Non-null [FVM_Path](../src/capi/path_c.cpp#L33); unchanged. |
| viewport | Ordered Stage bounds with strictly positive width and height, within +/- 1,000,000 path units. |
| near_depth | Finite positive threshold for W + Z/focal. |
| tolerance | Finite positive Stage-unit bound for per-axis chord approximation in the visible region. |
| max_work | Value from 1 to [FVM_SCENE3D_PROJECTED_PATH_MAX_WORK](../include/flashvm/scene3d.h#L542) (262144); limits subdivision, clipping and output work, not time in seconds. |
| out | Non-null writable pointer slot. On success receives a new path; caller must destroy it. |

## Result

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): a new path containing MOVE, LINE and CLOSE commands only. An empty path represents no visible filled contour. Each contour closes independently. The caller retains the original fill rule (even-odd or nonzero).
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid parameters or unsafe numeric clipping/projection.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): subdivision depth or work budget exhausted.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): allocation failed.

On any failure, the input path and out slot are unchanged. Release the result via [fvm_path_destroy](../include/flashvm/path.h#L64). Do not pass an owned pointer slot that would be leaked on replacement.

## Algorithm and limitations

Adaptive de Casteljau subdivision uses homogeneous numerator and depth variation to bound projected chord deviations. A control hull entirely outside one clip half-plane may be replaced by its chord without creating visible edges. Each flattened contour is clipped against depth and four Stage edges, then projected. The near/viewport intersection of a curved boundary is approximate; extremely small features at the tolerance scale can disappear. Closed and implicitly closed contours preserve winding through projection (reflection reverses winding consistently).

This API projects **fill geometry**, not stroking, texture coordinates, gradient sampling, screen-dependent line styles, z buffering or the display-list rendering path. It does not assert Flash Player clipping equivalence. See [rectangle clipping](FVM_SCENE3D_CLIP_RECT.md) and [path ABI](../include/flashvm/path.h).

Since 0.2523 [projective solid-fill rendering](AVM2_SPATIAL_RENDER.md) is integrated into direct raster and detached frame recording using the [device projection C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md). Spatial silhouettes and viewport outlines use the same path; strokes, bitmap/gradient, text and BitmapData.draw remain affine.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../include/flashvm/path.h#L64) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_project_fill_path` | function | [include/flashvm/scene3d.h:565](../include/flashvm/scene3d.h#L565) |
| `FVM_SCENE3D_PROJECTED_PATH_MAX_WORK` | macro / define | [include/flashvm/scene3d.h:542](../include/flashvm/scene3d.h#L542) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
