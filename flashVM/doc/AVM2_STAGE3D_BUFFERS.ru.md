# Буферы геометрии Stage3D (SWF 13 / FP11.0)

[English](AVM2_STAGE3D_BUFFERS.md) · [Жизненный цикл Stage3D](AVM2_STAGE3D.ru.md) ·
[Типизированные нативные буферы](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) ·
[Учебный пример](../examples/actionscript/swf13_stage3d/README.ru.md)

## Архитектура и доступность

Первая гостевая часть R14 предоставляет управляемые закрытые ссылочные типы
VertexBuffer3D и IndexBuffer3D из `flash.display3D`. Буфер создаёт только
живой Context3D. В ActionScript нет прямого конструктора, сырого указателя
провайдера или нативного токена. Интерпретатор и JIT используют общий C ABI.
Для создания буфера не нужна настроенная поверхность вывода. Выделенная
память обнулена; реальные данные принадлежат программному провайдеру.

Нативная запись владения переживает удаление контекста только до сборки
последней обёртки буфера. Удаление или замена контекста немедленно удаляет
устройство. Новый контекст не может использовать прежнюю обёртку, даже
если числовой токен совпал. Очистка GC допустима в любом порядке, без
разыменования уже освобождённых управляемых объектов.

## Справка

Методы выполняются синхронно в потоке владельца VM, требуют живого получателя
(кроме dispose) и возвращают void, если явно не указан иной тип.
Учитывается общий бюджет исполнения. Число параметров точное; появившаяся
позднее подсказка [Подсказка bufferUsage](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md) допускается с FP12/SWF23.

| Метод | Параметры и результат |
| --- | --- |
| `Context3D.createVertexBuffer(numVertices:int, data32PerVertex:int):VertexBuffer3D` | Положительное число вершин; 1..64 компоненты binary32 на вершину. Выделяет count × components × 4 байт. |
| `Context3D.createIndexBuffer(numIndices:int):IndexBuffer3D` | Положительное число 16-битных беззнаковых индексов. Выделяет count × 2 байт. |
| `VertexBuffer3D.uploadFromVector(data:Vector.<Number>, startVertex:int, numVertices:int):void` | Копирует первые numVertices × data32PerVertex значений с преобразованием Number в IEEE binary32, начиная с вершины назначения startVertex. |
| `IndexBuffer3D.uploadFromVector(data:Vector.<uint>, startOffset:int, count:int):void` | Копирует первые count значений (0..65535) в 16-битном виде с позиции назначения startOffset. |
| `VertexBuffer3D.uploadFromByteArray(data:ByteArray, byteArrayOffset:int, startVertex:int, numVertices:int):void` | Абсолютное байтовое смещение источника; копирует полные строки binary32 в вершины с startVertex. |
| `IndexBuffer3D.uploadFromByteArray(data:ByteArray, byteArrayOffset:int, startOffset:int, count:int):void` | Абсолютное байтовое смещение источника; копирует count плотных uint16 с позиции назначения startOffset. |
| `VertexBuffer3D.dispose():void`, `IndexBuffer3D.dispose():void` | Немедленно освобождает нативную память. Повтор безопасен, в том числе после удаления контекста. Недостижимые обёртки также освобождаются автоматически. |

Смещения загрузки неотрицательны, смещение назначения измерено в вершинах
или индексах, а не в байтах. Нулевое количество ничего не меняет при
корректных границах. Данные ByteArray должны быть заранее записаны
в little-endian: текущее свойство endian не преобразует сырые байты,
position и endian остаются неизменными. Ссылка на исходный Vector или
ByteArray не сохраняется. Проверки границ и всех индексов Vector предшествуют
изменению ресурса. Недопустимые размеры/диапазоны вызывают RangeError;
неверный тип источника или null — TypeError; удалённый буфер — Error.
Исчерпание ресурсов или бюджета может явно прервать операцию VM.

Общему устройству выделены 32 МиБ логического бюджета и 256 буферов;
в бюджет входят поверхности. VM также проверяет индивидуальный лимит
байтового выделения. Это не гарантия RSS процесса.

## Пример

```actionscript
var vb:VertexBuffer3D = ctx.createVertexBuffer(3, 2);
var positions:Vector.<Number> = new Vector.<Number>();
positions.push(0, 0, 1, 0, 0, 1);
vb.uploadFromVector(positions, 0, 3);

var ib:IndexBuffer3D = ctx.createIndexBuffer(3);
var order:Vector.<uint> = new Vector.<uint>();
order.push(0, 1, 2);
ib.uploadFromVector(order, 0, 3);
vb.dispose();
ib.dispose();
```

Это хранение геометрии, а не отрисованный треугольник. Хранилище текстур, AGAL
и привязка вершин имеют отдельные нативные договоры. Цветовое индексированное рисование доступно отдельно;
depth/stencil, композиция Stage и реальные GPU-провайдеры остаются в роадмапе.
Нативный тест проверяет каждый загруженный байт, счётчики ресурсов,
откат при ошибках, принудительный GC и изоляцию прежнего контекста
в интерпретаторе и нативном JIT.

[Реализация гостя](../src/avm2/stage3d_buffers.cpp) ·
[Жизненный цикл записи владения](../src/avm2/stage3d_objects.cpp) ·
[Нативная загрузка элементов](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) ·
[Проверка хранилища](../tests/avm2_stage3d.cpp)

[Привязка атрибутов AS3](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md) · [Context3DVertexBufferFormat](AVM2_CONTEXT3D_VERTEX_FORMAT.ru.md).

[Рисование треугольников цветового режима](AVM2_CONTEXT3D_DRAW_TRIANGLES.ru.md).
