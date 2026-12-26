# Урок AS3: упорядоченный Graphics.drawGraphicsData

[English](README.md) · [Исходник](DrawGraphicsDataTutorial.as) · [C ABI](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md)

Подготовить сборку player-images и ASC по [уроку геометрии SWF10](../swf10_geometry/README.ru.md). Из корня репозитория:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_draw_graphics_data/DrawGraphicsDataTutorial.as
```

1. Создать редактируемый путь и mesh с типизированными численными координатами.
2. Поместить solid fill, путь, следующую заливку, mesh и EndFill в Vector из IGraphicsData.
3. Нарисовать пакет в Shape. Две точки лежат внутри фигур, третья — снаружи.

Ожидается: `coverage true true false`.

| API | Назначение |
|---|---|
| [GraphicsPath, moveTo, lineTo](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md) | Построить первый треугольник. |
| [GraphicsTrianglePath, GraphicsSolidFill, GraphicsEndFill](../../../doc/AVM2_SWF10_GRAPHICS_DATA.ru.md) | Задать второй треугольник и переходы заливок. |
| [Graphics.drawGraphicsData / fvm_graphics_clip_draw_data](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) | Опубликовать весь пакет. |
| [hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверить покрытие. |

Stage3D и GPU не нужны. Входные записи можно менять для следующего рисования; ранее нарисованная геометрия не изменится.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_clip_draw_data` | function | [include/flashvm/graphics_data.h:29](../../../include/flashvm/graphics_data.h#L29) |
<!-- source-links:end -->
