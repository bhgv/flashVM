# Projective bitmap and gradient contours

[Русский](README.ru.md) · [Source](GraphicsProjectivePaintTutorial.as) · [C API](../../../doc/FVM_PROJECTIVE_PAINT.md)

Unlike explicit UV triangles, a regular bitmap or gradient style owns a local affine matrix. Matrix3D tilts both the shape and the paint; the renderer clips the path and inverse-projects device pixel centers into local paint coordinates.

## Build and run

From the repository root, follow the pinned ASC guide in [SWF10 geometry](../swf10_geometry/README.md).

```sh
cmake -S flashVM -B build-r04 -G Ninja -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-r04 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_graphics_projective_paint_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_projective_paint/GraphicsProjectivePaintTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_paint_render flashVM/tests/fixtures/avm2/graphics_projective_paint/GraphicsProjectivePaintMovie.as
```

1. Construct two bitmap texels and a local bitmap matrix.
2. Apply camera and Matrix3D to the clip; draw a rectangular bitmap fill.
3. Create a local gradient box; draw another rectangle on the same plane.
4. The timeline runner checks the trace, while the independent fixture checks the projected bitmap, a hole, mask, gradient midpoint/color filter, near crossing and hidden paint. Both interpreter and JIT use the same C rendering API.

- [GraphicsBitmapFill](../../../doc/AVM2_SWF10_GRAPHICS_BITMAP_FILL.md)
- [GraphicsGradientFill](../../../doc/AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md)
- [Projective Stage rendering](../../../doc/AVM2_SPATIAL_RENDER.md)
- [Inverse map and paint C ABI](../../../doc/FVM_PROJECTIVE_PAINT.md)

Normal Stage fills only; not Stage3D or perspective strokes.
