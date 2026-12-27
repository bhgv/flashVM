# Context3DVertexBufferFormat

[English](AVM2_CONTEXT3D_VERTEX_FORMAT.md) · [setVertexBufferAt](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md)

Класс констант FP11.0 / SWF13 `flash.display3D.Context3DVertexBufferFormat`
предоставляет неизменяемые String:

| Константа | Значение | Слов на атрибут |
| --- | --- | --- |
| FLOAT_1 | float1 | 1 |
| FLOAT_2 | float2 | 2 |
| FLOAT_3 | float3 | 3 |
| FLOAT_4 | float4 | 4 |
| BYTES_4 | bytes4 | 1 |

Первые четыре формата используют IEEE binary32, последний трактует одно
плотное слово как четыре нормированных байта. [setVertexBufferAt](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md)
выбирает формат одного слота, не изменяя разметку буфера.
Прямое создание запрещено. См. [нативное чтение атрибутов](FVM_GRAPHICS_VERTEX_READ.ru.md)
для текущего соглашения, не заявления эквивалентности GPU Adobe.
