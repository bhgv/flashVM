# fvm_graphics_device_info

[English](FVM_GRAPHICS_DEVICE_INFO.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Наблюдать опубликованное скалярное состояние без callback.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_info(const FVM_GraphicsDevice *device, FVM_GraphicsDeviceInfo *out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: живое устройство. out: задать struct_size=sizeof(*out). Копируются lost, width/height в пикселях, buffers, used_bytes, present_id; дескрипторов провайдера нет.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44) или [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null/неверного размера; выход при ошибке неизменен.

[Объявление](../include/flashvm/graphics_device.h#L121).

[fvm_graphics_device_memory](FVM_GRAPHICS_DEVICE_MEMORY.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_info` | function | [include/flashvm/graphics_device.h:141](../include/flashvm/graphics_device.h#L141) |
| `fvm_graphics_device_memory` | function | [include/flashvm/graphics_device.h:148](../include/flashvm/graphics_device.h#L148) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsDeviceInfo` | struct | [include/flashvm/graphics_device.h:42](../include/flashvm/graphics_device.h#L42) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
