# fvm_graphics_device_create_cpu

[English](FVM_GRAPHICS_DEVICE_CREATE_CPU.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Создать детерминированное эталонное устройство в памяти.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_create_cpu(const FVM_GraphicsDeviceConfig *config, FVM_GraphicsDevice **out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

config: пределы точного размера. out: записываемый указатель, неизменный при ошибке. Нет зависимости от ОС, GL или OpenCL.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46).

[Объявление](../include/flashvm/graphics_device.h#L110).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_cpu` | function | [include/flashvm/graphics_device.h:110](../include/flashvm/graphics_device.h#L110) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
