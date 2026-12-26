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

Принимает GraphicsPath, GraphicsTrianglePath, GraphicsSolidFill, GraphicsBitmapFill, GraphicsEndFill; обработка по порядку списка. SolidFill выбирает цвет (младшие 24 бита) и alpha (ограничение [0,1], NaN становится 0). [BitmapFill](AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md) копирует аффинную матрицу и флаги, удерживая живые пиксели. EndFill завершает текущую заливку. Пути используют текущее перо и winding; треугольники — существующий декодер mesh и локальный culling. Null-векторы пути эквивалентны пустым; полностью пустая запись mesh ничего не рисует. Явно пустой Vector индексов не выбирает треугольников. Null-запись, неверный тип и несогласованная геометрия — ошибка.

C ABI копирует команды и числа mesh, а не хранит изменяемые массивы AS3. Поля читаются напрямую, без вызова ActionScript. Нативная операция копирует текущее сохраняемое состояние и таблицу слотов путей, повторно использует существующие неизменяемые объекты путей и готовит новые части. Только при полном успехе таблицы обмениваются с сохранением идентичности исходного состояния и таблицы. При ошибке новые фигуры, позиция пера и стиль не публикуются. Общий бюджет учитывает записи и числа; пределы — 4096 записей и 1048576 чисел на список помимо отдельных лимитов пути и mesh.

| Результат | Значение |
|---|---|
| FVM_OK | Применён весь список. |
| FVM_INVALID_ARGUMENT | Неверный контекст/тип, запись/геометрия или предел одного ввода. |
| FVM_UNSUPPORTED | SWF ниже 10 либо неподдерживаемая возможность пути/mesh. |
| FVM_OUT_OF_MEMORY | Ошибка выделения или суммарный предел. |
| FVM_ERROR | Общий лимит работы или отмена исполнения. |

[Объявление](../include/flashvm/graphics_data.h#L29), [реализация](../src/capi/graphics_path_clip.cpp#L600), [декодер пути](../src/capi/graphics_path_clip.cpp#L433), [декодер mesh](../src/capi/graphics_path_clip.cpp#L472), [диспетчер AS3](../src/avm2/graphics.cpp#L126). Интерпретатор и JIT используют этот диспетчер и один C ABI. [Нативная регрессия](../tests/avm2_graphics_path_vector.cpp) проверяет C границу; [SWF-ролик](../tests/fixtures/avm2/graphics_data_draw/GraphicsDataDrawMovie.as) проверяет публикацию и откат при ошибке AS3.

Полный откат при неверных входах — гарантия FlashVM, не утверждение о поведении физического Flash Player. Остальные классы записей, readGraphicsData, мировая перспектива bitmap mesh и Stage3D открыты.

[Регрессия прямого и отложенного растра](../tests/avm2_graphics_data_render.cpp) сравнивает десять точек RGB и alpha в двух преобразованиях хоста, в том числе исходную заливку после отказа пакета.
