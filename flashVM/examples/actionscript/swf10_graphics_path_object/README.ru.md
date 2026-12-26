# Урок AS3: редактирование живого GraphicsPath

[English](README.md) · [Исходник](GraphicsPathObjectTutorial.as) · [Справочник класса](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md)

Из корня репозитория после подготовки сборки player-images и закреплённого компилятора ASC, как в [уроке геометрии SWF10](../swf10_geometry/README.ru.md):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_path_object/GraphicsPathObjectTutorial.as
```

1. Создать пустой путь, начать список команд перемещением и линией.
2. Создать второй объект на существующих векторах и добавить две линии. Оба объекта удерживают те же векторы.
3. Нарисовать готовый треугольник через Graphics.drawPath с его winding, проверить две точки.

Ожидаемый trace:

```text
commands 4 true
hit true false
```

| API | Назначение |
|---|---|
| [GraphicsPath, moveTo, lineTo](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md) | Создать и редактировать живой путь. |
| [Graphics.drawPath](../../../doc/AVM2_GRAPHICS_DRAWPATH.ru.md) | Нарисовать текущее содержимое векторов. |
| [Graphics.beginFill, endFill](../../../doc/FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md) | Выбрать текущий стиль и опубликовать сохраняемый путь. |
| [DisplayObject.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверить покрытие сохраняемой формы. |
| [fvm_graphics_path_vector_append](../../../doc/FVM_GRAPHICS_PATH_VECTOR_APPEND.ru.md) | Общее нативное добавление под интерпретатором и JIT. |

Пример не требует drawGraphicsData или GPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_path_vector_append` | function | [include/flashvm/graphics_path.h:70](../../../include/flashvm/graphics_path.h#L70) |
<!-- source-links:end -->
