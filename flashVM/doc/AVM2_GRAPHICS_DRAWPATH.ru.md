# Graphics.drawPath и cubicCurveTo

[English](AVM2_GRAPHICS_DRAWPATH.md) · [Урок AS3](../examples/actionscript/swf10_graphics_path/README.ru.md) · [C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md)

## API и доступность

```actionscript
drawPath(commands:Vector.<int>, data:Vector.<Number>,
         winding:String = "evenOdd"):void
cubicCurveTo(controlX1:Number, controlY1:Number,
             controlX2:Number, controlY2:Number,
             anchorX:Number, anchorY:Number):void
```

| Метод | Минимальный SWF | Параметры |
|---|---:|---|
| drawPath | 10 | Два ненулевых типизированных вектора и необязательное правило evenOdd либо nonZero. |
| cubicCurveTo | 13 | Две контрольные пары и конечная пара, конечные локальные координаты. |

Единая [таблица методов с версионным допуском](../src/avm2/graphics_methods.inc#L19) определяет привязку, вызовы и рефлексию. `drawPath` копирует типизированные векторы, списывает бюджет VM на элемент и передаёт данные в [общий C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md). [Таблица численных команд](FVM_GRAPHICS_PATH_BUILD.ru.md) содержит wide и кубический селектор SWF 13. `cubicCurveTo` использует обычное общее нативное перо. Интерпретатор и JIT вызывают эти реализации. [Мост AS3](../src/avm2/graphics.cpp#L274).

Вложенные прямоугольники с одинаковым обходом образуют отверстие при evenOdd и залитый центр при nonZero. Исходные массивы после рисования можно менять независимо от копии геометрии. Неверный селектор или длина не публикуют предшествующие действующие команды.

[Graphics.drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) отдельно доступен с SWF 10; использует общий [численный API mesh](FVM_GRAPHICS_MESH_BUILD.ru.md) для индексов, culling, UVT и контура.

## Ошибки и ограничения

FlashVM отображает некорректные и неподдержанные команды пути в ArgumentError #2004, null-векторы в TypeError #2007 и неверную специализацию вектора в TypeError #1034. Это текущий контракт реализации, а не полный исторический эталон ошибок. Неверное правило заливки отклоняется. SWF 9 не открывает drawPath; SWF 10 не открывает cubicCurveTo. Текущий предел воспроизведения SWF 10: собранный SWF 13 проверяет явный отказ допуска, а не воспроизведение. Численные и сохраняемые кубики проверяются через C ABI; реальное исполнение SWF 13 остаётся до R11.

[GraphicsPathCommand и GraphicsPathWinding](AVM2_SWF10_GRAPHICS_OPTIONS.ru.md) доступны с SWF 10. [GraphicsPath](AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md) подготавливает живые типизированные векторы для drawPath. [IGraphicsData и drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) также принимают нативную запись пути. Каждый drawPath создаёт отдельную сохраняемую часть; объединение заливок между вызовами и смешанные версии Loader требуют проверки. Действуют прежние ограничения рендерера.

[Тест SWF 10](../tests/fixtures/avm2/graphics_path/GraphicsPathMovie.as) · [Допуск SWF 9](../tests/fixtures/avm2/graphics_path_gate/GraphicsPathGateMovie.as) · [Отложенный тест кубики SWF 13](../tests/fixtures/avm2/graphics_path_cubic/GraphicsPathCubicMovie.as) · [Пиксельный тест](../tests/avm2_graphics_path_render.cpp)
