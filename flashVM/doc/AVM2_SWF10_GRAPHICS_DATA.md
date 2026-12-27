# SWF 10 graphics-data records and marker interfaces

[Русский](AVM2_SWF10_GRAPHICS_DATA.ru.md) · [Runnable AS3 tutorial](../examples/actionscript/swf10_graphics_data/README.md) · [GraphicsPath](AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) · [Graphics.drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md)

## Available records

| Class | Constructor fields and defaults | Native marker interfaces |
|---|---|---|
| GraphicsPath | commands=null, data=null, winding="evenOdd" | IGraphicsData, IGraphicsPath |
| GraphicsTrianglePath | vertices=null, indices=null, uvtData=null, culling="none" | IGraphicsData, IGraphicsPath |
| GraphicsSolidFill | color:uint=0, alpha:Number=1 | IGraphicsData, IGraphicsFill |
| [GraphicsBitmapFill](AVM2_SWF10_GRAPHICS_BITMAP_FILL.md) | bitmapData=null, matrix=null, repeat=true, smooth=false | IGraphicsData, IGraphicsFill |
| [GraphicsGradientFill](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md) | type="linear", colors/alphas/ratios/matrix=null, spread="pad", interpolation="rgb", focal=0 | IGraphicsData, IGraphicsFill |
| [GraphicsShaderFill](AVM2_SWF10_GRAPHICS_SHADER_FILL.md) | shader=null, matrix=null | IGraphicsData, IGraphicsFill |
| [GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.md) | thickness=NaN, pixelHinting=false, scaleMode="normal", caps="none", joints="round", miterLimit=3, fill=null | IGraphicsData, IGraphicsStroke |
| GraphicsEndFill | no arguments | IGraphicsData, IGraphicsFill |

Native GraphicsTrianglePath retains the exact Number/int/Number vectors; no implicit mesh copy or rendering occurs when it is constructed or edited. The culling setter accepts none, positive or negative; an invalid selector raises ArgumentError 2008 (FlashVM validation policy). SolidFill coerces color to uint and alpha to Number. The end-fill marker carries no drawing operands.

The [native class registry](../src/avm2/native_library_table.inc) retains stable token IDs. [Shared record implementation](../src/avm2/graphics_data_value.cpp) coerces constructor fields before allocation, keeps managed edges and updates only the selected typed field on successful writes. Rendering still uses the existing checked C ABIs through [Graphics.drawPath](AVM2_GRAPHICS_DRAWPATH.md) and [Graphics.drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md); there is no duplicated mesh decoder.

## Typed marker vectors

- `Vector.<IGraphicsData>` accepts the eight native records above.
- `Vector.<IGraphicsPath>` accepts GraphicsPath and GraphicsTrianglePath.
- `Vector.<IGraphicsFill>` accepts GraphicsSolidFill, GraphicsBitmapFill, GraphicsGradientFill, GraphicsShaderFill and GraphicsEndFill.
- `Vector.<IGraphicsStroke>` accepts GraphicsStroke.

All four have exact distinct class identities and initialize reference elements to null; incompatible values are rejected. [Specialization table](../src/avm2/vector_types.cpp) governs static TypeName and dynamic applytype; the common vector implementation also governs coercion, GC, fixed length and sequence operations.

This stage implements interfaces for the admitted native classes only. Authored implementations of the marker interfaces, typed AMF3 aliases, graphics record worker transport, other fill/stroke records, readGraphicsData and mixed-version loaders are not certified. SWF 9 excludes these native names; SWF 13 playback is not enabled.

[SWF 10 fixture](../tests/fixtures/avm2/graphics_data_objects/GraphicsDataObjectsMovie.as) · [SWF 9 gate](../tests/fixtures/avm2/graphics_data_gate/GraphicsDataGateMovie.as).

[Later-frame GC fixture](../tests/fixtures/avm2/graphics_data_gc/GraphicsDataGCMovie.as) keeps the entire list in a document member; both the records and their inner vectors must survive a host collection.

[Graphics.drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.md) accepts all eight native records in a bounded transactional list.
