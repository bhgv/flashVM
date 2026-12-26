# AS3 tutorial: ordered Graphics.drawGraphicsData

[Русский](README.ru.md) · [Source](DrawGraphicsDataTutorial.as) · [C ABI](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.md)

Prepare the player-images build and ASC using the [SWF10 geometry tutorial](../swf10_geometry/README.md). Run from the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_draw_graphics_data/DrawGraphicsDataTutorial.as
```

1. Construct one editable path and one mesh with typed numeric coordinates.
2. Push a solid fill, path, another fill, mesh and EndFill into a Vector of IGraphicsData.
3. Draw the batch into a Shape. Two points are inside the geometry, the last point is outside.

Expected: `coverage true true false`.

| API | Function |
|---|---|
| [GraphicsPath, moveTo, lineTo](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) | Build the first triangle. |
| [GraphicsTrianglePath, GraphicsSolidFill, GraphicsEndFill](../../../doc/AVM2_SWF10_GRAPHICS_DATA.md) | Encode the second triangle and fill transitions. |
| [Graphics.drawGraphicsData / fvm_graphics_clip_draw_data](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.md) | Publish the whole batch. |
| [hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Verify coverage. |

No Stage3D or GPU needed. The input record objects can be modified for a subsequent draw; earlier geometry stays unchanged.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_clip_draw_data` | function | [include/flashvm/graphics_data.h:29](../../../include/flashvm/graphics_data.h#L29) |
<!-- source-links:end -->
