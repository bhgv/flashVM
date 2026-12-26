# Урок AS3: типизированные графические записи

[English](README.md) · [Исходник](GraphicsDataTutorial.as) · [API графических данных](../../../doc/AVM2_SWF10_GRAPHICS_DATA.ru.md)

Из корня репозитория подготовить профиль player-images и закреплённый ASC по [уроку геометрии](../swf10_geometry/README.ru.md), затем:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_data/GraphicsDataTutorial.as
```

1. Создать запись с живым треугольником и запись сплошной заливки.
2. Поместить обе и маркер конца заливки в точный Vector.&lt;IGraphicsData&gt;.
3. Нарисовать треугольник передачей живых полей записей в уже поддерживаемые методы Graphics. Проверить внутреннюю и внешнюю точки.

```text
list 3 true true
hit true false
```

| API | Назначение |
|---|---|
| [GraphicsTrianglePath, GraphicsSolidFill, GraphicsEndFill, IGraphicsData](../../../doc/AVM2_SWF10_GRAPHICS_DATA.ru.md) | Создать и удержать типизированные записи. |
| [Graphics.drawTriangles](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) | Нарисовать текущий индексированный либо неиндексированный mesh. |
| [fvm_graphics_clip_draw_triangles](../../../doc/FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md) | Общий C ABI декодера и публикации численного mesh. |
| [DisplayObject.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверить покрытие сохраняемой фигуры. |

drawGraphicsData и GPU не требуются.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_clip_draw_triangles` | function | [include/flashvm/graphics_mesh.h:118](../../../include/flashvm/graphics_mesh.h#L118) |
<!-- source-links:end -->
