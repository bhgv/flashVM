# flash.display.GraphicsGradientFill (SWF 10)

[Русский](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.ru.md) · [Tutorial](../examples/actionscript/swf10_graphics_gradient_fill/README.md) · [GraphicsData](AVM2_SWF10_GRAPHICS_DATA.md) · [Batch C ABI](FVM_GRAPHICS_CLIP_DRAW_DATA.md)

A native, sealed, editable gradient description implements `IGraphicsData` and `IGraphicsFill`. Construction or a field assignment does not draw. A batch [copies the gradient](FVM_GRAPHICS_CLIP_DRAW_DATA.md) into retained paint at draw time; the input references remain live in the original record.

## Constructor and fields

```actionscript
new GraphicsGradientFill(type:String = "linear", colors:Array = null,
    alphas:Array = null, ratios:Array = null, matrix:Matrix = null,
    spreadMethod:String = "pad", interpolationMethod:String = "rgb",
    focalPointRatio:Number = 0);
```

| Field | Default and supported contract |
|---|---|
| type | `linear`; also `radial`. |
| colors | Null or native Array of RGB Numbers. At drawing, convert each number to uint32 and use its low 24 bits. |
| alphas | Null or native Array of finite Numbers; clamp to [0,1] and round to a byte. |
| ratios | Null or native Array of Numbers 0–255. Truncate toward zero; encoded positions must be nondecreasing. Equal positions form a hard edge. |
| matrix | Null (identity) or exact local Matrix, mapping the existing SWF gradient coordinate space to local pixels. Matrix coefficients are finite, bounded and invertible. |
| spreadMethod | `pad`; also `reflect`, `repeat`. |
| interpolationMethod | `rgb`; also `linearRGB`. |
| focalPointRatio | 0. For radial gradients the supported range is strictly between -1 and 1; ignored for linear gradients. |

All fields are writable, with AS3 coercion to the listed types. Wrong selector strings raise ArgumentError 2008 (FlashVM validation policy); a field write never draws. To create a gradient box, use `Matrix.createGradientBox` with width and height in local pixels. The three Arrays and Matrix are retained with their original managed identity. The private constructor slot does not overlap any of the eight fields.

## Drawing, errors and lifetime

A complete gradient requires three equally long Arrays of 1–15 **own numeric** elements. Null, sparse, inherited-only or nonnumeric elements fail at drawing; the batch never invokes ActionScript accessors, `valueOf` or other coercion callbacks. Colors wrap as uint32 (nonfinite becomes zero), alphas/positions must be finite. Subsequent edits to arrays, matrix or selectors change future batches only. The retained paint contains the copied stop bytes, matrix and flags. No source Array/Matrix is held by a completed paint. Both interpreter and JIT call the same C ABI; the GC traces the original fields through the record. The enclosing batch charges work for each of the three parallel arrays and rolls back all earlier records if validation, cancellation or allocation fails. At the AS3 method boundary invalid draw data raises ArgumentError 2004.

`beginGradientFill` and batch decoding reuse the same numeric selector/matrix and stop validation plus retained gradient publishing. The ordinary pen still permits its existing script coercions, unlike the transactional batch. Plain paths and triangle outlines without explicit UVT use the existing raster with [inverse projective paint](FVM_PROJECTIVE_PAINT.md) under Matrix3D. Gradient meshes with explicit UV/UVT remain unsupported. Focal endpoints, arbitrary user marker implementations, readGraphicsData, and all Stage3D functionality remain open. SWF9 rejects this class; SWF13 is not admitted.

[Field table](../src/avm2/graphics_data_value.cpp#L42) · [Common gradient decoder](../src/avm2/graphics_gradient.cpp) · [Batch gradient snapshot](../src/capi/graphics_gradient_data.cpp) · [Native C ABI](../src/capi/graphics_data_clip.cpp) · [SWF test](../tests/fixtures/avm2/graphics_gradient_data/GraphicsGradientDataMovie.as) · [Pixel regression](../tests/avm2_graphics_gradient_data_render.cpp) · [Headless C++98 regression](../tests/avm2_graphics_gradient_data.cpp).

The signature and fields were checked against the [AIR SDK public reference](https://airsdk.dev/reference/actionscript/3.0/flash/display/GraphicsGradientFill.html). The implementation's bounded and callback-free transaction rules are FlashVM choices, not a physical Flash Player conformance claim.
