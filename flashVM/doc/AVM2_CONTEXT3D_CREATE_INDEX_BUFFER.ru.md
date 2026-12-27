# Context3D.createIndexBuffer

[English](AVM2_CONTEXT3D_CREATE_INDEX_BUFFER.md) · [Буферы Stage3D](AVM2_STAGE3D_BUFFERS.ru.md) · [Туториал](../examples/actionscript/swf13_stage3d_buffers/README.ru.md)

Выделить независимый нулевой индексный буфер. Каждый индекс адресует вершину 16-битным значением.

## Синтаксис

```actionscript
createIndexBuffer(numIndices:int):IndexBuffer3D
```

## Аргументы

| Имя | Значение |
| --- | --- |
| `numIndices` | Положительное число индексов, по два байта на индекс. |

## Результат и владение

Возвращает управляемый IndexBuffer3D с нативным токеном. Неверный размер или переполнение объёма вызывает RangeError. Исчерпание бюджета или выделения передаётся как ошибка VM. Рисование или привязка вершин не выполняются.

## Доступность

FP11.0 / SWF 13. Импорт класса из flash.display3D. Вызов у владельца VM, синхронно; общий бюджет нативной работы. Нет аппаратного GPU или ожидания сетевых операций. Точные исторические номера ошибок пока не подтверждены.

## Пример

```actionscript
ctx.createIndexBuffer(3);
```

См. полный пример и управление жизненным циклом выше.

[Реализация](../src/avm2/stage3d_buffers.cpp#L168) · [C API](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md).
