# Local stroke outline C ABI

[Русский](FVM_PATH_STROKE_OUTLINE.ru.md) · [C89 tutorial](../examples/embedding/stroke_outline/README.md) · [AS3 tutorial](../examples/actionscript/swf10_projective_stroke/README.md)

[Public declaration](../include/flashvm/stroke_outline.h) · [Implementation](../src/capi/stroke_outline.cpp) · [Test](../tests/stroke_outline.cpp)

```c
FVM_Result fvm_path_stroke_outline(
    const FVM_Path *centerline, double width,
    unsigned start_cap, unsigned end_cap, unsigned join,
    double miter_limit, double tolerance, unsigned long max_work,
    FVM_Path **out);
```

The function converts a borrowed local centerline to an owned set of closed coverage polygons. Bodies, end caps and outer turns all use the same positive winding. Fill with **nonzero** winding and zero stroke width; intersections are one coverage union and must not be composited primitive by primitive. Straight joins reuse the existing clipped-miter geometry. Closed contours have no end caps. Consecutive identical points and isolated moves have no body.

| Parameter | Meaning |
|---|---|
| centerline | Valid local path with move, line, quadratic, cubic and close commands. |
| width | Positive local thickness, at most 4096 pixels. Hairline is not accepted. |
| start_cap, end_cap | 0 round, 1 butt, 2 square. |
| join | 0 round, 1 bevel, 2 clipped miter. |
| miter_limit | Ratio in half stroke widths, 1 through 255.99609375. |
| tolerance | 0.000001 through 1 local pixel; curve/arc approximation. |
| max_work | 1 through [FVM_PATH_STROKE_OUTLINE_MAX_WORK](../include/flashvm/stroke_outline.h#L30), counts source walk, subdivision, emitted commands. |
| out | Writable destination handle, caller owns it after success. |

The operation is independent of raster SDK and VM. Errors preserve out: invalid selectors or coordinates give [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), exhausted work/depth gives [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48), allocation failure gives [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). An empty path succeeds. Output coordinates must fit the existing path limits.

## Spatial rendering

Normal positive-width strokes with pixel hinting off use local tolerance 1/32 pixel and the existing [device clipping](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md) afterwards. Each projected polygon is filled, not stroked, so camera/viewport clipping edges do not manufacture a new cap or join. Solid, bitmap and gradient strokes share this coverage; bitmap/gradient sample through [the inverse map](FVM_PROJECTIVE_PAINT.md). The detached recording retains projected geometry and copied style. Point hits on normal strokes continue to use local geometric tests.

This is a bounded local approximation. Curves use subdivision and round internal joints; zoom or near-plane magnification can expose the local tolerance. No claim is made of exact Adobe AA. PixelHinting, partial axis scale modes, native SWF-authored stroke variants and BitmapData.draw's spatial basis require separate verification/work.

For a screen-width pen, first use [centerline projection](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.md), then expand the projected chain. This is the path for none and hairline without pixelHinting; see the linked limitations.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_stroke_outline` | function | [include/flashvm/stroke_outline.h:48](../include/flashvm/stroke_outline.h#L48) |
| `FVM_PATH_STROKE_OUTLINE_MAX_WORK` | macro / define | [include/flashvm/stroke_outline.h:30](../include/flashvm/stroke_outline.h#L30) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
