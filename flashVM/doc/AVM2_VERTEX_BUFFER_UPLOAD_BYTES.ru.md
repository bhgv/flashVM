# VertexBuffer3D.uploadFromByteArray

[English](AVM2_VERTEX_BUFFER_UPLOAD_BYTES.md) · [Буферы Stage3D](AVM2_STAGE3D_BUFFERS.ru.md) · [Туториал](../examples/actionscript/swf13_stage3d_buffers/README.ru.md)

Копировать плотные байты little-endian из ByteArray, не меняя позицию.

## Синтаксис

```actionscript
uploadFromByteArray(data:ByteArray, byteArrayOffset:int, startVertex:int, numVertices:int):void
```

## Аргументы

| Имя | Значение |
| --- | --- |
| `data` | ByteArray с плотными компонентами binary32. |
| `byteArrayOffset` | Неотрицательное смещение в байтах от начала доступного префикса. |
| `startVertex` | Неотрицательный индекс элемента назначения, не смещение в байтах. |
| `numVertices` | Неотрицательное число элементов назначения. Ноль — без записи; источник должен содержать весь запрошенный диапазон. |

## Результат и владение

Возвращает void. RangeError при отрицательном или выходящем за пределы диапазоне, коротком источнике; TypeError при неверном типе; Error на удалённом или устаревшем владельце. Весь диапазон проверяется до синхронного копирования провайдером. Источник остаётся у вызывающего.

## Доступность

FP11.0 / SWF 13. Импорт класса из flash.display3D. Вызов у владельца VM, синхронно; общий бюджет нативной работы. Нет аппаратного GPU или ожидания сетевых операций. Точные исторические номера ошибок пока не подтверждены.

## Пример

```actionscript
vertices.uploadFromByteArray(bytes, 1, 1, 1);
```

См. полный пример и управление жизненным циклом выше.

[Реализация](../src/avm2/stage3d_buffers.cpp#L141) · [C API](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md).
