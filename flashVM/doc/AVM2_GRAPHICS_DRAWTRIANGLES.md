# Graphics.drawTriangles

[Русский](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_graphics_triangles/README.md) · [Shared C ABI](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md)

```actionscript
drawTriangles(vertices:Vector.<Number>, indices:Vector.<int> = null,
              uvtData:Vector.<Number> = null, culling:String = "none"):void
```

Minimum SWF 10. The shared [method table](../src/avm2/graphics_methods.inc#L19) handles binding, reflection and calls. The [native bridge](../src/avm2/graphics.cpp#L356) validates types and charges VM work per copied element. Interpreted and native JIT code both enter the same bridge.

| Argument | Meaning |
|---|---|
| vertices | Local x/y pixel pairs, required. |
| indices | Optional triangle index triples. Null uses successive triples of vertices; an empty Vector draws nothing. |
| uvtData | Optional UV or UVT per vertex; UV is normalized bitmap space, T is the interpolation weight. |
| culling | none, positive (clockwise y-down), negative (counterclockwise y-down); culls the specified orientation before display transformation. |

Begin a fill, call drawTriangles, end the fill. Numeric vectors are copied. The bitmap remains live until rendering, and an independent render recording snapshots its pixels. Ordinary affine solid and explicit bitmap UV/UVT use the shared [mesh raster](FVM_GRAPHICS_MESH_DRAW.md). Under Matrix3D, explicit bitmap UV/UVT also use [bounded device projection](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md): clip before division and compose local texture weights with reciprocal world depth. A positive-winding contour is used for geometry/hit tests. Degenerate triangles are skipped. Invalid input does not append partial drawing.

Malformed selectors and geometry map to ArgumentError #2004; null vertices to TypeError #2007; wrong typed vectors to TypeError #1034. These are current implementation contracts, not a complete historical oracle. SWF 9 excludes the method. The playback admission ceiling remains SWF 10.

### Remaining compatibility

[TriangleCulling](AVM2_SWF10_GRAPHICS_OPTIONS.md) is available from SWF 10. [GraphicsTrianglePath and IGraphicsData](AVM2_SWF10_GRAPHICS_DATA.md) are supported by [drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.md). No explicit gradient UV, Stage3D, or triangle anti-aliasing guarantee. [Normal positive-width strokes](FVM_PATH_STROKE_OUTLINE.md) share projected coverage with inverse paint sampling; screen-dependent stroke modes remain open. Solid projected/vector-sink paths use the outline; ordinary bitmap/gradient without UV uses [projective path fill](FVM_PROJECTIVE_PAINT.md) under Matrix3D. Stroke/coverage follow the existing path implementation. Test real movies separately from admission gates.

[SWF 10 fixture](../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as) · [SWF 9 gate](../tests/fixtures/avm2/graphics_triangles_gate/GraphicsTrianglesGateMovie.as) · [Pixel regression](../tests/avm2_graphics_triangles_render.cpp)

[Shader fill without explicit UVT](AVM2_SWF10_GRAPHICS_SHADER_FILL.md) uses the ordinary paint plane for indexed triangles in the current FlashVM CPU profile; see the independent [projected pixel tutorial](../examples/actionscript/swf10_shader_projective/README.md). Explicit Shader UVT remains unsupported.
