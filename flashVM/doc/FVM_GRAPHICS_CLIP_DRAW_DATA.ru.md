# fvm_graphics_clip_draw_data

[English](FVM_GRAPHICS_CLIP_DRAW_DATA.md) · [Записи AS3](AVM2_SWF10_GRAPHICS_DATA.ru.md) · [Урок](../examples/actionscript/swf10_draw_graphics_data/README.ru.md)

```c
FVM_Result fvm_graphics_clip_draw_data(FVM_Context *context, FVM_Object *clip,
    FVM_Object *records, unsigned int swf_version);
```

| Аргумент | Назначение |
|---|---|
| context | Живой контекст-владелец, поток встроенной VM. |
| clip | Нативный сохраняемый display-клип этого контекста. |
| records | Точный управляемый Vector из IGraphicsData того же контекста; вызывающий удерживает его. |
| swf_version | Уровень вызывающего ролика, не ниже 10. |

Принимает GraphicsPath, GraphicsTrianglePath, GraphicsSolidFill, GraphicsBitmapFill, GraphicsGradientFill, GraphicsShaderFill, GraphicsStroke, GraphicsEndFill; обработка по порядку списка. SolidFill выбирает цвет (младшие 24 бита) и alpha (ограничение [0,1], NaN становится 0). [BitmapFill](AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md) копирует аффинную матрицу и флаги, удерживая живые пиксели. [GradientFill](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.ru.md) копирует точки, матрицу и селекторы живой записи; три массива должны иметь собственные числовые элементы. [GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.ru.md) выбирает толщину, селекторы и вложенную сплошную/градиентную/bitmap-обводку, не меняя заливку фигуры. Null fill или NaN thickness отключает линию. EndFill завершает текущую заливку. Пути используют текущее перо и winding; треугольники — существующий декодер mesh и локальный culling. Null-векторы пути эквивалентны пустым; полностью пустая запись mesh ничего не рисует. Явно пустой Vector индексов не выбирает треугольников. Null-запись, неверный тип и несогласованная геометрия — ошибка.

C ABI копирует команды, числа mesh и точки градиента, а не хранит изменяемые массивы AS3. Поля читаются напрямую, без вызова ActionScript. Нативная операция копирует текущее сохраняемое состояние и таблицу слотов путей, повторно использует существующие неизменяемые объекты путей и готовит новые части. Только при полном успехе таблицы обмениваются с сохранением идентичности исходного состояния и таблицы. При ошибке новые фигуры, позиция пера и стиль не публикуются. Общий бюджет учитывает записи, вложенные заливки и числа; пределы — 4096 записей и 1048576 чисел на список помимо отдельных лимитов пути и mesh.

| Результат | Значение |
|---|---|
| [FVM_OK](../include/flashvm/flashvm.h#L44) | Применён весь список. |
| [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) | Неверный контекст/тип, запись/геометрия или предел одного ввода. |
| [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) | SWF ниже 10 либо неподдерживаемая возможность пути/mesh. |
| [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) | Ошибка выделения или суммарный предел. |
| [FVM_ERROR](../include/flashvm/flashvm.h#L45) | Общий лимит работы или отмена исполнения. |

[Объявление](../include/flashvm/graphics_data.h#L29), [реализация](../src/capi/graphics_data_clip.cpp#L233), [декодер пути](../src/capi/graphics_data_clip.cpp#L90), [декодер mesh](../src/capi/graphics_data_clip.cpp#L129), [диспетчер AS3](../src/avm2/graphics.cpp#L129). Интерпретатор и JIT используют этот диспетчер и один C ABI. [Нативная регрессия](../tests/avm2_graphics_path_vector.cpp) проверяет C границу; [SWF-ролик](../tests/fixtures/avm2/graphics_data_draw/GraphicsDataDrawMovie.as) проверяет публикацию и откат при ошибке AS3.

Полный откат при неверных входах — гарантия FlashVM, не утверждение о поведении физического Flash Player. Явные bitmap mesh при Matrix3D используют [ограниченную проекцию устройства](FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md). Остальные классы записей, readGraphicsData, экранозависимые перспективные обводки и Stage3D открыты. Покрытие normal [проецируется до рисования](FVM_PATH_STROKE_OUTLINE.ru.md). Обычная перспективная bitmap/gradient-заливка использует [обратную карту](FVM_PROJECTIVE_PAINT.ru.md).

[Регрессия прямого и отложенного растра](../tests/avm2_graphics_data_render.cpp) сравнивает десять точек RGB и alpha в двух преобразованиях хоста, в том числе исходную заливку после отказа пакета.

[GraphicsShaderFill](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md) снимает программу, параметры, привязки и аффинную матрицу; неверные записи отвергают весь пакет.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_clip_draw_data` | function | [include/flashvm/graphics_data.h:29](../include/flashvm/graphics_data.h#L29) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
