# Context3D.createVertexBuffer

[English](AVM2_CONTEXT3D_CREATE_VERTEX_BUFFER.md) · [Буферы Stage3D](AVM2_STAGE3D_BUFFERS.ru.md) · [Туториал](../examples/actionscript/swf13_stage3d_buffers/README.ru.md)

Выделить нулевой вершинный буфер на устройстве владеющего Context3D. В каждой вершине фиксированное число плотных 32-битных компонент.

## Синтаксис

```actionscript
createVertexBuffer(numVertices:int, data32PerVertex:int):VertexBuffer3D
```

## Аргументы

| Имя | Значение |
| --- | --- |
| `numVertices` | Положительное число вершин. |
| `data32PerVertex` | 1–64 компоненты binary32 на вершину, по четыре байта. |

## Результат и владение

Возвращает управляемый VertexBuffer3D с нативным токеном; общедоступного конструктора нет. Неверный размер или переполнение объёма вызывают RangeError. Лимит устройства и ошибки выделения передаются как ошибки VM. Настроенный back buffer не нужен.

## Доступность

FP11.0 / SWF 13. Импорт класса из flash.display3D. Вызов у владельца VM, синхронно; общий бюджет нативной работы. Нет аппаратного GPU или ожидания сетевых операций. Точные исторические номера ошибок пока не подтверждены.

## Пример

```actionscript
ctx.createVertexBuffer(3, 2);
```

См. полный пример и управление жизненным циклом выше.

[Реализация](../src/avm2/stage3d_buffers.cpp#L168) · [C API](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md).
