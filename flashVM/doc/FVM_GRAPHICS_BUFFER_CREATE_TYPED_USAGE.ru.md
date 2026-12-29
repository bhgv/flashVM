# fvm_graphics_buffer_create_typed_usage

[English](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.md) · [Типизированное создание](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) ·
[Запрос подсказки](FVM_GRAPHICS_BUFFER_USAGE.ru.md) · [API AS3](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md)

Создаёт обнулённый типизированный буфер геометрии с неизменяемой
подсказкой использования в общей таблице ресурсов устройства. Библиотека flashvm.

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_create_typed_usage(FVM_GraphicsDevice *device,
    FVM_GraphicsBufferKind kind, size_t count, unsigned int components,
    FVM_GraphicsBufferUsage usage, FVM_GraphicsHandle *out);
```

- device: заимствованное живое устройство потока владельца.
- kind: вершины F32 или индексы U16, не RAW.
- count: положительное число вершин или индексов.
- components: 1..64 компонента F32 на вершину или ровно один U16 на индекс.
- usage: [`FVM_GRAPHICS_BUFFER_STATIC_DRAW`](../include/flashvm/graphics_buffer.h#L30) (0) или
  [`FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW`](../include/flashvm/graphics_buffer.h#L31) (1). Оба допускают обновление.
- out: записываемый токен, неизменен при отказе. Устройство владеет ресурсом;
  [`fvm_graphics_buffer_dispose`](../include/flashvm/graphics_device.h#L160) освобождает его.

Лимиты байтов и ресурсов как у [`fvm_graphics_buffer_create_typed`](../include/flashvm/graphics_buffer.h#L56).
Прежняя функция делегирует с STATIC_DRAW. Размеры публичных структур и ABI
старых провайдеров не меняются. Подсказка — метаданные, а не ограничение записи
или отображение памяти. CPU и callbacks ABI-v1 выделяют память одинаково;
для будущих провайдеров возможно опциональное расширение политики.

Возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) при публикации; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверной
разметке, enum, числе или out; [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) при отказе выделения/бюджета;
прочие ошибки провайдера передаются. Синхронно, только поток владельца,
без повторного входа из callback. Неверный usage не вызывает callback.

```c
FVM_GraphicsHandle vb;
FVM_Result result = fvm_graphics_buffer_create_typed_usage(device,
    FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 2, FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW, &vb);
```

[Реализация](../src/capi/graphics_buffer_typed.c) ·
[Нативная проверка](../tests/graphics_buffer_typed_fixture.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_create_typed` | function | [include/flashvm/graphics_buffer.h:56](../include/flashvm/graphics_buffer.h#L56) |
| `fvm_graphics_buffer_create_typed_usage` | function | [include/flashvm/graphics_buffer.h:66](../include/flashvm/graphics_buffer.h#L66) |
| `fvm_graphics_buffer_dispose` | function | [include/flashvm/graphics_device.h:160](../include/flashvm/graphics_device.h#L160) |
| `FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW` | enum constant | [include/flashvm/graphics_buffer.h:31](../include/flashvm/graphics_buffer.h#L31) |
| `FVM_GRAPHICS_BUFFER_STATIC_DRAW` | enum constant | [include/flashvm/graphics_buffer.h:30](../include/flashvm/graphics_buffer.h#L30) |
| `FVM_GRAPHICS_BUFFER_VERTEX_F32` | enum constant | [include/flashvm/graphics_buffer.h:21](../include/flashvm/graphics_buffer.h#L21) |
| `FVM_GraphicsBufferKind` | enum | [include/flashvm/graphics_buffer.h:18](../include/flashvm/graphics_buffer.h#L18) |
| `FVM_GraphicsBufferUsage` | enum | [include/flashvm/graphics_buffer.h:28](../include/flashvm/graphics_buffer.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
