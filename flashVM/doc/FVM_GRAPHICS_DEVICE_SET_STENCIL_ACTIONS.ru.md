# fvm_graphics_device_set_stencil_actions

[English](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.md) · [Stencil](GRAPHICS_STENCIL.ru.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_set_stencil_actions(FVM_GraphicsDevice *device,
    FVM_GraphicsCull faces, FVM_GraphicsCompare compare, FVM_GraphicsStencilAction both_pass,
    FVM_GraphicsStencilAction depth_fail, FVM_GraphicsStencilAction stencil_fail);
```

Установить сравнение и три операции обновления выбранных лицевых/обратных граней. [`FVM_GraphicsCull`](../include/flashvm/graphics_device.h#L254) задаёт изменяемые записи (NONE — ни одной; FRONT, BACK, FRONT_AND_BACK — выбранные грани), не меняя отсечение граней. Сравнение применяется к маскированным reference и S8 назначения в этом порядке. Три операции выбираются соответственно при обоих pass, depth fail и depth pass/stencil fail. Каждая — значение [`FVM_GraphicsStencilAction`](../include/flashvm/graphics_stencil.h#L19). Неверные селекторы дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) без изменения любой грани. Исходное состояние — ALWAYS и три KEEP. Успешное изменение сохраняет другую грань, reference/маски, глубину и цветовой pipeline.

Устройство заимствовано, живое, настроено с общей эталонной D24S8; вызов выполняется в потоке владельца. [`FVM_OK`](../include/flashvm/flashvm.h#L44) при успехе, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверном адресе/аргументе, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) при отсутствии D24S8, либо ошибка устройства/поверхности при потере или отсутствии настройки. Нет выделения, блокирования, обращения к провайдеру, present и неявного рисования. Успешная перенастройка и потеря сбрасывают состояние, неудачная настройка его сохраняет. Это договор эталона CPU, а не проверенная эквивалентность GPU. [Рабочий пример C90](../examples/embedding/graphics_depth/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_actions` | function | [include/flashvm/graphics_stencil.h:62](../include/flashvm/graphics_stencil.h#L62) |
| `FVM_GraphicsCompare` | enum | [include/flashvm/graphics_device.h:292](../include/flashvm/graphics_device.h#L292) |
| `FVM_GraphicsCull` | enum | [include/flashvm/graphics_device.h:254](../include/flashvm/graphics_device.h#L254) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsStencilAction` | enum | [include/flashvm/graphics_stencil.h:19](../include/flashvm/graphics_stencil.h#L19) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
