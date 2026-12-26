# GraphicsStroke: reusable line style

[Русский](README.ru.md) · [GraphicsStroke reference](../../../doc/AVM2_SWF10_GRAPHICS_STROKE.md) · [Batch C ABI](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.md)

This lesson prepares a solid line style, draws a path, changes the live record and draws another path. The earlier orange stroke keeps its width and color. The second stroke is blue and thinner; a null fill disables subsequent strokes.

## Build and run

From the repository root, configure the player-images profile (CMake, C++98 compiler, Ninja), build the timeline runner, then use pinned ASC and Java as explained in the [SWF10 fixture guide](../swf10_geometry/README.md).

```sh
cmake -S flashVM -B build-r04 -G Ninja -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_stroke/GraphicsStrokeTutorial.as
```

1. Construct `GraphicsSolidFill` and `GraphicsStroke` with pixel width and cap/join options.
2. Append an open GraphicsPath to Vector.<IGraphicsData>. drawGraphicsData copies both stroke and geometry.
3. Reuse the same objects. Change the width to 4, color and path; draw again.
4. Set `fill = null` to disable the pen in another batch.

The runner compares [expected trace](GraphicsStrokeTutorial.trace.txt) in interpreter and JIT. For pixel validation of solid, gradient and bitmap strokes see the [real raster fixture](../../../tests/fixtures/avm2/graphics_stroke_data/GraphicsStrokeDataMovie.as). This exercise does not require Stage3D.

## Demonstrated APIs

- [GraphicsStroke: thickness, caps, joints, fill](../../../doc/AVM2_SWF10_GRAPHICS_STROKE.md)
- [GraphicsSolidFill and IGraphicsData](../../../doc/AVM2_SWF10_GRAPHICS_DATA.md)
- [GraphicsPath: moveTo, lineTo, commands, data](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.md)
- [drawGraphicsData, transactional C API](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.md)

[Source with English/Russian comments](GraphicsStrokeTutorial.as).
