# Graphics.drawPath and cubicCurveTo

[Русский](AVM2_GRAPHICS_DRAWPATH.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_graphics_path/README.md) · [C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.md)

## API and availability

```actionscript
drawPath(commands:Vector.<int>, data:Vector.<Number>,
         winding:String = "evenOdd"):void
cubicCurveTo(controlX1:Number, controlY1:Number,
             controlX2:Number, controlY2:Number,
             anchorX:Number, anchorY:Number):void
```

| Method | Minimum SWF | Arguments |
|---|---:|---|
| drawPath | 10 | Two non-null typed vectors and optional winding, evenOdd or nonZero. |
| cubicCurveTo | 13 | Two control pairs and an anchor pair, finite local coordinates. |

One [version-gated method table](../src/avm2/graphics_methods.inc#L19) governs binding, calls, and reflection. `drawPath` snapshots the typed vectors, charges VM work per element and delegates to [shared C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.md). The numeric [command table](FVM_GRAPHICS_PATH_BUILD.md) includes wide commands and the SWF 13 cubic selector. `cubicCurveTo` uses the ordinary shared native pen. Both interpreter and JIT reach these native implementations. [AS3 bridge](../src/avm2/graphics.cpp#L274).

Equal winding nested rectangles produce a hole for evenOdd and a filled center for nonZero. The original arrays can be changed after drawing without affecting the copied geometry. Invalid selectors or lengths do not publish earlier effective commands.

[Graphics.drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md) is separately available from SWF 10; it uses the shared [numerical mesh API](FVM_GRAPHICS_MESH_BUILD.md) for indices, culling, UVT and outline.

## Errors and limitations

FlashVM maps malformed and unsupported path command data to ArgumentError #2004, null vectors to TypeError #2007 and wrong typed vectors to TypeError #1034. These are current implementation contracts, not a complete historical error oracle. Invalid winding is rejected. SWF 9 excludes drawPath; SWF 10 excludes cubicCurveTo. The current playback admission ceiling remains SWF 10: the compiled SWF 13 fixture checks explicit rejection, not successful playback. Numeric and retained cubic operations are tested through the C ABI; actual SWF 13 dispatch remains for R11.

[GraphicsPathCommand and GraphicsPathWinding](AVM2_SWF10_GRAPHICS_OPTIONS.md) are available from SWF 10. [GraphicsPath](AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) prepares live typed vectors for drawPath. [IGraphicsData and drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.md) also accept the native path record. Each drawPath call uses a separate retained part; cross-call fill merging and mixed Loader rules require further tests. Existing renderer limits apply.

[SWF 10 fixture](../tests/fixtures/avm2/graphics_path/GraphicsPathMovie.as) · [SWF 9 gate](../tests/fixtures/avm2/graphics_path_gate/GraphicsPathGateMovie.as) · [Deferred SWF 13 cubic fixture](../tests/fixtures/avm2/graphics_path_cubic/GraphicsPathCubicMovie.as) · [Pixel regression](../tests/avm2_graphics_path_render.cpp)
