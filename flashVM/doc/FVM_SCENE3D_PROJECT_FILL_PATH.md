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
| local | Non-null [FVM_Path](../include/flashvm/path.h); unchanged. |
| viewport | Ordered Stage bounds with strictly positive width and height, within +/- 1,000,000 path units. |
| near_depth | Finite positive threshold for W + Z/focal. |
| tolerance | Finite positive Stage-unit bound for per-axis chord approximation in the visible region. |
| max_work | Value from 1 to [FVM_SCENE3D_PROJECTED_PATH_MAX_WORK](../include/flashvm/scene3d.h#L542) (262144); limits subdivision, clipping and output work, not time in seconds. |
| out | Non-null writable pointer slot. On success receives a new path; caller must destroy it. |

## Result

- `FVM_OK`: a new path containing MOVE, LINE and CLOSE commands only. An empty path represents no visible filled contour. Each contour closes independently. The caller retains the original fill rule (even-odd or nonzero).
- `FVM_INVALID_ARGUMENT`: invalid parameters or unsafe numeric clipping/projection.
- `FVM_UNSUPPORTED`: subdivision depth or work budget exhausted.
- `FVM_OUT_OF_MEMORY`: allocation failed.

On any failure, the input path and out slot are unchanged. Release the result via [fvm_path_destroy](../include/flashvm/path.h#L64). Do not pass an owned pointer slot that would be leaked on replacement.

## Algorithm and limitations

Adaptive de Casteljau subdivision uses homogeneous numerator and depth variation to bound projected chord deviations. A control hull entirely outside one clip half-plane may be replaced by its chord without creating visible edges. Each flattened contour is clipped against depth and four Stage edges, then projected. The near/viewport intersection of a curved boundary is approximate; extremely small features at the tolerance scale can disappear. Closed and implicitly closed contours preserve winding through projection (reflection reverses winding consistently).

This API projects **fill geometry**, not stroking, texture coordinates, gradient sampling, screen-dependent line styles, z buffering or the display-list rendering path. It does not assert Flash Player clipping equivalence. See [rectangle clipping](FVM_SCENE3D_CLIP_RECT.md) and [path ABI](../include/flashvm/path.h).
