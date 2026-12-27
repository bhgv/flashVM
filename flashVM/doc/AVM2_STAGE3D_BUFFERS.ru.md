# Буферы геометрии Stage3D (FP11.0 / SWF 13)

[English](AVM2_STAGE3D_BUFFERS.md) · [Жизненный цикл контекста](AVM2_STAGE3D.ru.md) · [C ABI](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) · [Туториал](../examples/actionscript/swf13_stage3d_buffers/README.ru.md)

## API

| Метод | Договор |
| --- | --- |
| [`Context3D.createVertexBuffer`](AVM2_CONTEXT3D_CREATE_VERTEX_BUFFER.ru.md)`(numVertices:int, data32PerVertex:int):VertexBuffer3D` | Положительное число, 1–64 компоненты IEEE binary32 в вершине. Нулевое хранилище принадлежит устройству. |
| [`Context3D.createIndexBuffer`](AVM2_CONTEXT3D_CREATE_INDEX_BUFFER.ru.md)`(numIndices:int):IndexBuffer3D` | Положительное число, плотные беззнаковые 16-битные индексы. |
| [`VertexBuffer3D.uploadFromVector`](AVM2_VERTEX_BUFFER_UPLOAD_VECTOR.ru.md)`(data:Vector.<Number>, startVertex:int, numVertices:int):void` | Копировать от нулевого элемента Vector в диапазон назначения; сужать компоненты до binary32 со знаком нуля и каноническим тихим NaN. |
| [`IndexBuffer3D.uploadFromVector`](AVM2_INDEX_BUFFER_UPLOAD_VECTOR.ru.md)`(data:Vector.<uint>, startOffset:int, count:int):void` | Копировать от нулевого элемента, брать младшие 16 бит uint. |
| [`VertexBuffer3D.uploadFromByteArray`](AVM2_VERTEX_BUFFER_UPLOAD_BYTES.ru.md)`(data:ByteArray, byteArrayOffset:int, startVertex:int, numVertices:int):void` | Копировать плотные байты little-endian с явного смещения. |
| [`IndexBuffer3D.uploadFromByteArray`](AVM2_INDEX_BUFFER_UPLOAD_BYTES.ru.md)`(data:ByteArray, byteArrayOffset:int, startOffset:int, count:int):void` | Аналогично, два байта на индекс. |
| [`VertexBuffer3D.dispose`](AVM2_VERTEX_BUFFER_DISPOSE.ru.md)`():void`, [`IndexBuffer3D.dispose():void`](AVM2_INDEX_BUFFER_DISPOSE.ru.md) | Немедленно освободить нативный токен; повторный dispose безвреден. |

Фабрики — методы живого Context3D, не общедоступные конструкторы. Входные данные копируются синхронно: изменение или удаление источника не меняет копию. Смещение источника и диапазон назначения независимы. Endian и position ByteArray не изменяются и не переопределяют формат готовых байтов. Нулевые диапазоны (в том числе в конце) разрешены без записи; отрицательные диапазоны и короткие источники вызывают RangeError, неверный тип источника — TypeError. Общий лимит устройства относится ко всем ресурсам.

## Владение и нативное исполнение

Управляемый объект удерживает создавший Context3D обычной GC-связью.
Нативный ресурс владеет ссылкой на запись идентичности и локальным токеном устройства, а не указателем на другой объект VM. Dispose контекста либо замена фильма немедленно удаляет данные и инвалидирует все ссылки. Запись идентичности живёт до освобождения всех ссылок, поэтому ни повторное использование адреса устройства, ни порядок финализации не допускает старый токен. Загрузка использует общий нативный реестр и проверяет весь диапазон до callback провайдера. Оба движка AVM2 вызывают один код с общим нативным бюджетом работы.

См. [реализацию](../src/avm2/stage3d_buffers.cpp), [типизированный C API](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) и [учёт ресурсов хостом](FVM_STAGE3D_INFO.ru.md). Тестовый фильм компилируется в SWF вне Git.

## Ограничения

Это хранилища и жизненный цикл FP11.0, не рисование и не GPU-драйвер. Подсказки использования более поздних профилей, привязка вершинных атрибутов, Program3D, текстуры, depth/stencil, шейдеры и композиция Stage открыты. Исторические номера ошибок Flash Player и крайние случаи округления binary32 требуют внешнего эталона. Тест наблюдает число и объём нативных ресурсов, удаление и оба движка; реальный вывод загруженных байтов — последующий критерий приёмки.

Исторический справочник: [VertexBuffer3D](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/VertexBuffer3D.html), [IndexBuffer3D](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/IndexBuffer3D.html).
