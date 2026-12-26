# Project a line centerline into device pixels

[Русский](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.ru.md) · [Stroke outline](FVM_PATH_STROKE_OUTLINE.md) · [C89 example](../examples/embedding/stroke_outline/README.md) · [AS3 tutorial](../examples/actionscript/swf10_projective_stroke/README.md)

A local stroke (normal scale mode) expands into coverage before projection; a screen-width stroke instead projects the centerline first and then expands its coverage in device pixels. Unlike projecting a fill, this operation never closes an open contour or joins portions separated by an invisible interval.

## Declaration

[scene3d.h](../include/flashvm/scene3d.h#L602), static library flashvm.

```c
FVM_Result fvm_scene3d_project_centerline_device(
    const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device,
    const FVM_Path *local,
    const FVM_PathBounds *viewport,
    double near_depth,
    double tolerance,
    unsigned long max_work,
    FVM_Path **out);
```

| Argument | Meaning |
|---|---|
| world | Borrowed finite local-to-world matrix, local z=0. |
| camera | Borrowed finite projection center and positive focal distance in stage pixels. |
| stage_to_device | Borrowed finite host affine applied after perspective division. |
| local | Borrowed valid centerline with move, line, quadratic, cubic and close commands. |
| viewport | Closed finite device rectangle, positive width/height, bounds within ±1,000,000 pixels. |
| near_depth | Positive normalized homogeneous depth threshold. |
| tolerance | Finite positive chord approximation tolerance in device pixels. |
| max_work | 1 through [FVM_SCENE3D_PROJECTED_PATH_MAX_WORK](../include/flashvm/scene3d.h#L542); bounds traversal, subdivision, clipping and output. |
| out | Writable destination handle, unchanged on failure. |

The operation shares curve subdivision and the five homogeneous halfspaces with [filled path projection](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md). It emits independent MOVE/LINE chains; an explicitly closed wholly visible contour remains closed, while an intersected ring starts at an outside vertex to retain joined visible chains across the old seam. Isolated points produce no line. Clip before division.

[FVM_OK](../include/flashvm/flashvm.h#L44) returns an owned path (possibly empty); destroy with [fvm_path_destroy](../include/flashvm/path.h#L64). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid input or numerically unsafe intersection, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) exhausted work/precision and [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) allocation failure. No context, callbacks, managed references or graphics SDK. The caller must not modify the borrowed inputs concurrently.

For screen-width rendering, widen the clipping rectangle by the maximum cap/join extent before calling this function, then fill the result of [fvm_path_stroke_outline](FVM_PATH_STROKE_OUTLINE.md). This prevents synthetic caps at visible viewport edges. A near-depth cut still terminates the chain. FlashVM uses this path for positive-width none and hairline (one device pixel) without pixelHinting, reusing local inverse sampling for bitmap and gradient paint. Near-plane cap behavior, exact AA, partial axis modes, hinted lines and spatial screen-width hit test precision are not certified against Flash Player.

Use the shared coverage and hit test constructor [fvm_scene3d_screen_stroke_outline_device](FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.md).

[Implementation](../src/avm2/scene3d_centerline.cpp) · [Shared subdivision](../src/avm2/scene3d_path_common.hpp) · [Numeric test](../tests/avm2_scene3d_path.cpp) · [Pixel fixture](../tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../include/flashvm/path.h#L64) |
| `fvm_path_stroke_outline` | function | [include/flashvm/stroke_outline.h:48](../include/flashvm/stroke_outline.h#L48) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_project_centerline_device` | function | [include/flashvm/scene3d.h:601](../include/flashvm/scene3d.h#L601) |
| `FVM_SCENE3D_PROJECTED_PATH_MAX_WORK` | macro / define | [include/flashvm/scene3d.h:542](../include/flashvm/scene3d.h#L542) |
| `fvm_scene3d_screen_stroke_outline_device` | function | [include/flashvm/scene3d.h:620](../include/flashvm/scene3d.h#L620) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
