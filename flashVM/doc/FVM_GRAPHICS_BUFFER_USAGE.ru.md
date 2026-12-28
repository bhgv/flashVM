# fvm_graphics_buffer_usage

[English](FVM_GRAPHICS_BUFFER_USAGE.md) · [Создание с подсказкой](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.ru.md) ·
[Разметка геометрии](FVM_GRAPHICS_BUFFER_INFO.ru.md)

Читает неизменяемую подсказку живого типизированного токена геометрии.
Библиотека flashvm.

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_usage(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsBufferUsage *out);
```

device — заимствованное живое устройство потока владельца.
handle — принадлежащий ему живой типизированный буфер вершин или индексов.
out — записываемый указатель на enum.
Возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) и копирует STATIC_DRAW или DYNAMIC_DRAW; возвращает
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при null out, отсутствующем, чужом, удалённом,
потерянном или нетипизированном токене, не меняя out.
Без callback, выделения и заимствования памяти провайдера.

```c
FVM_GraphicsBufferUsage usage;
FVM_Result result = fvm_graphics_buffer_usage(device, vertex, &usage);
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
| `fvm_graphics_buffer_usage` | function | [include/flashvm/graphics_buffer.h:75](../include/flashvm/graphics_buffer.h#L75) |
| `FVM_GraphicsBufferUsage` | enum | [include/flashvm/graphics_buffer.h:28](../include/flashvm/graphics_buffer.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
