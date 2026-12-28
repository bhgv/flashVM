# fvm_graphics_device_set_stencil_reference

[English](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.md) · [Stencil](GRAPHICS_STENCIL.ru.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_set_stencil_reference(FVM_GraphicsDevice *device,
    unsigned int reference, unsigned int read_mask, unsigned int write_mask);
```

Установить младшие восемь бит reference, read_mask и write_mask; исходные значения 0, 255, 255. read_mask применяется к обоим сравниваемым значениям. После вычисления нового байта только биты write_mask заменяют старый S8; ноль запрещает обновление stencil. Вызов не меняет ни записи граней, ни обычный pipeline, ни пиксели.

Устройство заимствовано, живое, настроено с общей эталонной D24S8; вызов выполняется в потоке владельца. [`FVM_OK`](../include/flashvm/flashvm.h#L44) при успехе, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверном адресе/аргументе, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) при отсутствии D24S8, либо ошибка устройства/поверхности при потере или отсутствии настройки. Нет выделения, блокирования, обращения к провайдеру, present и неявного рисования. Успешная перенастройка и потеря сбрасывают состояние, неудачная настройка его сохраняет. Это договор эталона CPU, а не проверенная эквивалентность GPU. [Рабочий пример C90](../examples/embedding/graphics_depth/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_reference` | function | [include/flashvm/graphics_stencil.h:71](../include/flashvm/graphics_stencil.h#L71) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
