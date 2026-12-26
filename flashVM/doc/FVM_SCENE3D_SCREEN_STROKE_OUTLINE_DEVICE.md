# Project a screen-width stroke outline

[Русский](FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.ru.md) · [Centerline API](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.md) · [Local outline](FVM_PATH_STROKE_OUTLINE.md) · [C89 tutorial](../examples/embedding/stroke_outline/README.md)

Use this context-free C ABI for positive screen widths, including a one-pixel hairline. It expands the viewport to account for caps and joins, projects the centerline, then expands the pen. The same coverage constructor serves spatial rendering and shape hit testing.

## Declaration

```c
FVM_Result fvm_scene3d_screen_stroke_outline_device(
    const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device,
    const FVM_Path *local,
    const FVM_PathBounds *viewport,
    double width,
    unsigned start_cap,
    unsigned end_cap,
    unsigned join,
    double miter_limit,
    FVM_Path **out);
```

| Argument | Meaning |
|---|---|
| world, camera | Finite local-to-world matrix, positive focal distance. |
| stage_to_device | Finite host affine; use identity for logical Stage hit tests. |
| local | Borrowed valid centerline, unchanged. |
| viewport | Positive device rectangle, including after padding within the bounded ±1,000,000 coordinate domain. |
| width | Positive device width up to 4096; pass 1 for hairline. |
| start_cap, end_cap, join, miter_limit | Selectors and limits of [fvm_path_stroke_outline](FVM_PATH_STROKE_OUTLINE.md). |
| out | Writable path handle; owned on success and unchanged on failure. |

Fixed policies: normalized near depth 1e-6, projected curve tolerance 1/8 pixel, outline tolerance 1/32 pixel, bounded work in both stages. The returned polygons are filled with nonzero winding (not stroked again). The outline may extend beyond the input viewport. Release using [fvm_path_destroy](../include/flashvm/path.h#L64).

[FVM_OK](../include/flashvm/flashvm.h#L44) may return an empty outline; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid input or unsafe arithmetic; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) denotes work/precision limits and [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) denotes allocation failure. No VM, callback or raster backend required. Do not change borrowed inputs concurrently.

For hit testing, use the Stage identity affine, a small positive viewport containing the query point, and [fvm_path_hit_test](../include/flashvm/path.h#L103) with width zero and nonzero winding. Physical host device coverage may differ from logical Stage pixels under host scaling. Near-plane cap behavior, partial axis modes, pixelHinting, exact AA and Flash Player equivalence are not certified.

[Implementation](../src/capi/scene3d_centerline.cpp) · [Numeric test](../tests/avm2_scene3d_path.cpp) · [AS3 SWF fixture](../tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as).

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
| `fvm_path_hit_test` | function | [include/flashvm/path.h:103](../include/flashvm/path.h#L103) |
| `fvm_path_stroke_outline` | function | [include/flashvm/stroke_outline.h:48](../include/flashvm/stroke_outline.h#L48) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_screen_stroke_outline_device` | function | [include/flashvm/scene3d.h:620](../include/flashvm/scene3d.h#L620) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
