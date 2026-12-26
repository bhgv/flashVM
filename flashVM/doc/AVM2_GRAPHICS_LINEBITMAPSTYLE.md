# Graphics.lineBitmapStyle

[Русский](AVM2_GRAPHICS_LINEBITMAPSTYLE.ru.md) · [GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.md) · [Bitmap paint](AVM2_SWF10_GRAPHICS_BITMAP_FILL.md)

Select bitmap paint for the currently enabled Graphics stroke. First call `lineStyle` to establish width and shape of the stroke; the bitmap method does not change those selectors. Supported for the admitted SWF 10 runtime; it is not exposed to SWF 9 callers.

```actionscript
graphics.lineBitmapStyle(bitmap:BitmapData, matrix:Matrix = null,
    repeat:Boolean = true, smooth:Boolean = false):void
```

| Argument | Meaning |
|---|---|
| bitmap | Live same-context bitmap; null disables the current stroke. |
| matrix | Optional native Matrix mapping bitmap pixels to local drawing coordinates. Null uses identity. Coefficients must be finite and bounded to ±1000000; the determinant magnitude must be at least 1e-20. |
| repeat | true repeats the image. false uses the shared nonrepeating sampler. |
| smooth | false uses nearest sampling; true uses the existing premultiplied-alpha bilinear sampler. |

Returns void. If there is no enabled stroke, no brush is published. With an enabled stroke, a disposed bitmap or invalid matrix causes ArgumentError 2004. Invalid argument count/type follows the shared Graphics method checking/coercion. The renderer retains live bitmap identity and a copied matrix independently of the shape fill. A later lineStyle or lineGradientStyle replaces the currently selected stroke paint without modifying previously drawn parts. The implementation uses the same native bitmap style function as GraphicsStroke, not an interpreter-specific implementation.

```actionscript
var image:BitmapData = new BitmapData(2, 2, false, 0x0080ff);
graphics.lineStyle(8);
graphics.lineBitmapStyle(image);
graphics.moveTo(20, 20);
graphics.lineTo(100, 20);
```

[Runtime dispatcher](../src/avm2/graphics.cpp) · [Style publisher](../src/standard/bitmap_fill.cpp) · [Live pixel regression](../tests/fixtures/avm2/graphics_stroke_data/GraphicsStrokeDataMovie.as) · [Tutorial](../examples/actionscript/swf10_graphics_stroke/README.md).

Null behavior, bounds and callback-free native publication are FlashVM policies. [Normal positive-width perspective strokes](FVM_PATH_STROKE_OUTLINE.md) use local inverse bitmap sampling. Physical Flash Player parity, screen-dependent perspective modes and mixed-version loaders are not certified.
