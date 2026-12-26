# flash.display.GraphicsBitmapFill (SWF 10)

[Русский](AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_graphics_bitmap_fill/README.md) · [GraphicsData](AVM2_SWF10_GRAPHICS_DATA.md) · [Batch C ABI](FVM_GRAPHICS_CLIP_DRAW_DATA.md)

```actionscript
new GraphicsBitmapFill(bitmapData:BitmapData = null,
                       matrix:Matrix = null,
                       repeat:Boolean = true,
                       smooth:Boolean = false);
```

All four public fields are typed and writable. The constructor and property writes retain exact managed BitmapData and Matrix identities; changing a field does not itself draw. The record implements IGraphicsData and IGraphicsFill, so it can be placed in either corresponding typed Vector. The new class token is appended rather than renumbering existing record and Vector IDs.

When the record appears in a drawGraphicsData batch, the current affine matrix coefficients and repeat/smooth flags are copied into a retained bitmap descriptor. The source BitmapData remains live: pixel writes after drawing are visible. A later change to the original Matrix does not move an already published paint. A null bitmap ends the current fill; non-finite/out-of-bounds matrix coefficients, a singular matrix, foreign ownership and a disposed bitmap fail without publishing the batch.

The native [bitmap style helper](../src/standard/bitmap_fill.cpp#L142) is shared with beginBitmapFill. Paths use the regular affine bitmap paint in 2D and [projective paint](FVM_PROJECTIVE_PAINT.md) under Matrix3D; meshes with explicit UV/UVT use their own normalized texture coordinates. The existing raster semantics and bounds apply, including [projective explicit bitmap UV/UVT meshes](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) and inverse point sampling of ordinary contours in world perspective. The record does not introduce new sampling modes.

[Field table](../src/avm2/graphics_data_value.cpp#L38) · [Native batch](../src/capi/graphics_data_clip.cpp#L233) · [SWF fixture](../tests/fixtures/avm2/graphics_bitmap_data/GraphicsBitmapDataMovie.as) · [Raster verification](../tests/avm2_graphics_bitmap_data_render.cpp).

The constructor signature and interfaces were checked against the [AIR SDK public reference](https://airsdk.dev/reference/actionscript/3.0/flash/display/GraphicsBitmapFill.html). The implementation's transactional error behavior and bounded matrix policy are FlashVM choices; this is not physical Flash Player conformance.
