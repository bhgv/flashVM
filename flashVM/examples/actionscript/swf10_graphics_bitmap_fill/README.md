# AS3 tutorial: a live bitmap fill record

[Русский](README.ru.md) · [Source](GraphicsBitmapFillTutorial.as) · [API](../../../doc/AVM2_SWF10_GRAPHICS_BITMAP_FILL.md)

Prepare the player-images build and ASC using the [SWF10 geometry tutorial](../swf10_geometry/README.md). Run from the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_bitmap_fill/GraphicsBitmapFillTutorial.as
```

1. Create a 2×2 BitmapData and a 20× scaling Matrix.
2. Construct a native GraphicsBitmapFill and a square GraphicsPath; put them in the typed list with GraphicsEndFill.
3. Draw once. Edit the matrix and one bitmap pixel. The record still exposes the live objects, while the published matrix is a copy.
4. Check an interior and exterior point.

Expected:
```text
live true 16711680
coverage true false
```

| API | Function |
|---|---|
| [GraphicsBitmapFill](../../../doc/AVM2_SWF10_GRAPHICS_BITMAP_FILL.md) | Create a live bitmap style record. |
| [GraphicsPath](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) | Create the square. |
| [Graphics.drawGraphicsData](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.md) | Publish the batch. |
| [hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Check coverage. |

No Stage3D required. The native pixel regression separately verifies that the matrix snapshot and later pixel writes affect direct and detached raster output as intended.
