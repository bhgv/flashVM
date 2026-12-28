# fvm_graphics_buffer_create

[English](FVM_GRAPHICS_BUFFER_CREATE.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Создать нулевой нативный буфер с непереиспользуемым токеном.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_buffer_create(FVM_GraphicsDevice *device, size_t bytes, FVM_GraphicsHandle *out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: активное устройство, поверхность не нужна. bytes: положительная длина в оставшемся бюджете. out: записываемый токен, неизменен при ошибке. Дескриптор провайдера не выдаётся.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null/нуля; [FVM_ERROR](../include/flashvm/flashvm.h#L45) при потере/нарушении контракта; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при нехватке бюджета/слотов/памяти; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) при исчерпании токенов; статус провайдера.

[Объявление](../include/flashvm/graphics_device.h#L149).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_buffer_create` | function | [include/flashvm/graphics_device.h:149](../include/flashvm/graphics_device.h#L149) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
