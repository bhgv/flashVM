# fvm_graphics_buffer_info

[English](FVM_GRAPHICS_BUFFER_INFO.md) · [Графическое устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_buffers/README.ru.md)

Скопировать неизменяемую разметку живого RAW или типизированного буфера.

## Синтаксис

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsBufferInfo *out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

- device: заимствованное устройство потока владельца.
- handle: живой токен данного устройства; указатель провайдера не выдаётся.
- out: записываемая структура точного размера, struct_size равно sizeof(*out). Содержит kind, elements, components, stride в байтах, полное число bytes. Для прежнего RAW элементы/components/stride нулевые; bytes остаётся содержательным.

Только поток владельца; не входить повторно из callback провайдера. Нативный API независим от профиля SWF; привязка типизированных буферов AS3 в этой серии ещё не реализована.

## Результаты

[FVM_OK](../include/flashvm/flashvm.h#L44) копирует разметку. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null/неверного размера out, чужого/удалённого токена или потерянного устройства. При ошибке out неизменен. Нет callback провайдера или выделений.

## Пример

```c
FVM_GraphicsBufferInfo layout;
FVM_Result result;
layout.struct_size = sizeof(layout);
result = fvm_graphics_buffer_info(device, vertex, &layout);
```

[Старые байтовые буферы](FVM_GRAPHICS_BUFFER_CREATE.ru.md) · [Разметка](FVM_GRAPHICS_BUFFER_INFO.ru.md) · [Загрузка элементов](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) · [Реализация](../src/capi/graphics_buffer_typed.c).

[Токены текстур](GRAPHICS_TEXTURE.ru.md) отклоняются этим интерфейсом; используйте [texture info](FVM_GRAPHICS_TEXTURE_INFO.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_info` | function | [include/flashvm/graphics_buffer.h:55](../include/flashvm/graphics_buffer.h#L55) |
| `FVM_GraphicsBufferInfo` | struct | [include/flashvm/graphics_buffer.h:28](../include/flashvm/graphics_buffer.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
