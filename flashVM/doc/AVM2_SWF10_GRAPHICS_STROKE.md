# flash.display.GraphicsStroke (SWF 10)

[Русский](AVM2_SWF10_GRAPHICS_STROKE.ru.md) · [Tutorial](../examples/actionscript/swf10_graphics_stroke/README.md) · [Graphics data](AVM2_SWF10_GRAPHICS_DATA.md) · [Batch C ABI](FVM_GRAPHICS_CLIP_DRAW_DATA.md)

A sealed editable stroke descriptor implements IGraphicsStroke and IGraphicsData, not IGraphicsFill. It lets a script assemble a line style and geometry before sending the list to Graphics.drawGraphicsData. A stroke's fill describes the paint inside the line; it does not change the independent current shape fill.

## Signature and fields

```actionscript
new GraphicsStroke(thickness:Number = NaN, pixelHinting:Boolean = false,
    scaleMode:String = "normal", caps:String = "none", joints:String = "round",
    miterLimit:Number = 3, fill:IGraphicsFill = null);
```

| Field | Default and supported behavior |
|---|---|
| thickness | NaN disables strokes. Other Numbers clamp at drawing to 0–255 local pixels; zero is the existing hairline. |
| pixelHinting | false; use the retained renderer's pixel hinting if true. |
| scaleMode | normal, none, horizontal or vertical, as for lineStyle. |
| caps | none (butt), round or square, with equal start/end styles. |
| joints | round, bevel or miter. |
| miterLimit | 3; miter joints clamp the ratio to [1,255]. NaN uses the default. |
| fill | Null, GraphicsSolidFill, GraphicsGradientFill, GraphicsBitmapFill or GraphicsEndFill; the original managed reference is retained. |

All seven fields can be read or changed without drawing. Invalid selectors raise ArgumentError 2008 (FlashVM policy); incompatible field types fail coercion. FlashVM also admits omitted thickness as NaN. Compare the [AIR SDK public signature](https://airsdk.dev/reference/actionscript/3.0/flash/display/GraphicsStroke.html) for the ActionScript interface.

## Drawing and lifetime

Send a Vector.<IGraphicsData> containing the stroke and then a GraphicsPath or GraphicsTrianglePath. Null fill, GraphicsEndFill or NaN thickness disables the stroke (FlashVM policy). Solid RGB and alpha, gradient stop data/matrix and bitmap matrix/flags are copied into retained paint at draw time; the bitmap's pixel source stays live. Updating the record does not change earlier paths. The current shape fill remains unchanged.

Stroke and nested record decoding are callback-free, require same-context native objects and use the batch work budget. A malformed nested fill, allocation failure or exhausted work rolls back the entire batch including any earlier path/stroke. The same [line style publisher](../src/standard/line_style_state.cpp) is used by AS1/AS2 lineStyle, AS3 lineStyle and GraphicsStroke. [Gradient](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md) and [bitmap](AVM2_SWF10_GRAPHICS_BITMAP_FILL.md) stroke use the same style descriptors as fills, with independent pen fields. A new stroke replaces the previous current bitmap/gradient, not already drawn geometry.

[Graphics.lineBitmapStyle](AVM2_GRAPHICS_LINEBITMAPSTYLE.md) applies the same native bitmap-style publisher directly through the ordinary pen.

## Implementation and limitations

[Constructor/field table](../src/avm2/graphics_data_value.cpp) · [marker types](../src/avm2/native_library.cpp) · [raw nested decoding](../src/capi/graphics_paint_data.cpp) · [direct AS3 dispatcher](../src/avm2/graphics.cpp) · [headless regression](../tests/avm2_graphics_stroke_data.cpp) · [pixel regression](../tests/avm2_graphics_stroke_data_render.cpp).

Custom IGraphicsStroke/IGraphicsFill implementations, arbitrary Vector generic specializations, readGraphicsData, exact physical Flash stroke rasterization and screen-dependent perspective stroke modes are not certified. [Normal positive-width strokes](FVM_PATH_STROKE_OUTLINE.md) use projected local coverage and inverse paint sampling. SWF 13 admission and Stage3D remain open.
[Affine PBJ grid](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) · [Retained Shader painting](AVM2_SWF10_GRAPHICS_SHADER_FILL.md).
