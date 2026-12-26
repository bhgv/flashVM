# AS3 tutorial: typed graphics-data records

[Русский](README.ru.md) · [Source](GraphicsDataTutorial.as) · [Graphics data API](../../../doc/AVM2_SWF10_GRAPHICS_DATA.md)

From repository root, prepare the player-images profile and pinned ASC as in the [geometry tutorial](../swf10_geometry/README.md), then:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_data/GraphicsDataTutorial.as
```

1. Build a live triangle record and solid-fill record.
2. Place both and an end-fill marker into an exact Vector.&lt;IGraphicsData&gt;.
3. Draw the triangle by passing the live record fields into the already supported Graphics methods. Test one inside and one outside point.

```text
list 3 true true
hit true false
```

| API | Purpose |
|---|---|
| [GraphicsTrianglePath, GraphicsSolidFill, GraphicsEndFill, IGraphicsData](../../../doc/AVM2_SWF10_GRAPHICS_DATA.md) | Create and retain typed records. |
| [Graphics.drawTriangles](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.md) | Draw the current indexed or non-indexed mesh. |
| [fvm_graphics_clip_draw_triangles](../../../doc/FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md) | Shared C ABI for the numerical mesh decoder and publication. |
| [DisplayObject.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Verify retained shape coverage. |

No drawGraphicsData or GPU is required.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_clip_draw_triangles` | function | [include/flashvm/graphics_mesh.h:118](../../../include/flashvm/graphics_mesh.h#L118) |
<!-- source-links:end -->
