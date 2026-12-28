# fvm_graphics_device_get_stencil

[English](FVM_GRAPHICS_DEVICE_GET_STENCIL.md) · [Stencil](GRAPHICS_STENCIL.ru.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_get_stencil(const FVM_GraphicsDevice *device,
    FVM_GraphicsStencilState *out);
```

Скопировать принятое состояние обеих граней, reference, read/write-масок. Вызывающий задаёт out->struct_size = sizeof([`FVM_GraphicsStencilState`](../include/flashvm/graphics_stencil.h#L45)); out доступен для записи и не null. Нулевой адрес или неверный размер дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Внутренние указатели не выдаются. При отказе out неизменен. Снимок описывает настройки, не пиксели; read_reference_depth копирует реальные байты D24S8.

Устройство заимствовано, живое, настроено с общей эталонной D24S8; вызов выполняется в потоке владельца. [`FVM_OK`](../include/flashvm/flashvm.h#L44) при успехе, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверном адресе/аргументе, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) при отсутствии D24S8, либо ошибка устройства/поверхности при потере или отсутствии настройки. Нет выделения, блокирования, обращения к провайдеру, present и неявного рисования. Успешная перенастройка и потеря сбрасывают состояние, неудачная настройка его сохраняет. Это договор эталона CPU, а не проверенная эквивалентность GPU. [Рабочий пример C90](../examples/embedding/graphics_depth/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_get_stencil` | function | [include/flashvm/graphics_stencil.h:79](../include/flashvm/graphics_stencil.h#L79) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:60](../src/capi/graphics_device_internal.h#L60) |
| `FVM_GraphicsStencilState` | struct | [include/flashvm/graphics_stencil.h:45](../include/flashvm/graphics_stencil.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
