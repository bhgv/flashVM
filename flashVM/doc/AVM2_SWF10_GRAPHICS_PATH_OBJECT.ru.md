# flash.display.GraphicsPath (SWF 10)

[English](AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) · [Урок AS3](../examples/actionscript/swf10_graphics_path_object/README.ru.md) · [Общий C ABI живых векторов](FVM_GRAPHICS_PATH_VECTOR_APPEND.ru.md) · [Graphics.drawPath](AVM2_GRAPHICS_DRAWPATH.ru.md)

## API и владение

```actionscript
new GraphicsPath(commands:Vector.<int> = null,
                 data:Vector.<Number> = null,
                 winding:String = "evenOdd");
```

Нативный класс использует точное имя SWF 10 и идентичность управляемого объекта VM. Оба вектора могут быть null, заменяются и остаются живыми: конструктор и запись свойств удерживают ссылки, а не копируют содержимое. При вызове метода с null создаётся отсутствующий вектор, и ссылка публикуется только после успешного добавления. Setter winding допускает только `evenOdd` и `nonZero`; иначе поднимает ArgumentError 2008, не меняя прежний winding.

| Метод | Параметры | Добавляемая команда и значения |
|---|---|---|
| moveTo | x, y | MOVE_TO, x, y |
| lineTo | x, y | LINE_TO, x, y |
| curveTo | controlX, controlY, anchorX, anchorY | CURVE_TO, четыре числа |
| wideMoveTo | x, y | WIDE_MOVE_TO, 0, 0, x, y |
| wideLineTo | x, y | WIDE_LINE_TO, 0, 0, x, y |

Передать сохранённые векторы в [Graphics.drawPath](AVM2_GRAPHICS_DRAWPATH.ru.md), чтобы создать видимую фигуру. Сам объект GraphicsPath не рисует.

## Общая архитектура исполнения

[Таблица нативных классов](../src/avm2/native_library_table.inc), [допуск версии](../src/avm2/builtin_version.hpp), [реализация объекта](../src/avm2/graphics_path_value.cpp) и [объявление C ABI](../include/flashvm/graphics_path.h#L70). Интерпретатор и JIT используют один диспетчер методов. Координаты приводятся до чтения текущих векторов; общий helper добавления проверяет селектор, резервирует оба буфера с учётом общего бюджета работы и памяти, затем добавляет без выделений. Числа копируются, идентичность векторов сохраняется. Поля класса — нативные управляемые связи, видимые GC. Fixed-векторы выдают RangeError 1126 до изменения любого из них.

Ограничение конечных координат и отсутствие частичной записи — политика FlashVM, а не гарантия совпадения исторической семантики ошибок. SWF 9 не может разрешить класс через ABC или рефлексию. Нативный объект реализует [IGraphicsPath и IGraphicsData](AVM2_SWF10_GRAPHICS_DATA.ru.md). Объект можно передать в [пакет drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md). `cubicCurveTo` пока не публикуется.

[Многотиковый тест](../tests/fixtures/avm2/graphics_path_object_gc/GraphicsPathObjectGCMovie.as) удерживает объект полем документа, а векторы — только через него. Хост вызывает GC между тиками до позднего добавления.

## Проверка

[Ролик SWF 10](../tests/fixtures/avm2/graphics_path_object/GraphicsPathObjectMovie.as) · [Ворота SWF 9](../tests/fixtures/avm2/graphics_path_object_gate/GraphicsPathObjectGateMovie.as). Сигнатуры сопоставлены с [открытым справочником AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/display/GraphicsPath.html); это не проверка на оригинальном Adobe Player.
