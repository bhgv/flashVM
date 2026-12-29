# fvm_graphics_buffer_upload

[English](FVM_GRAPHICS_BUFFER_UPLOAD.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Скопировать проверенный диапазон байт в существующий буфер.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_buffer_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, size_t offset, const void *data, size_t bytes);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: устройство-владелец. handle: живой свой токен. offset/bytes: диапазон внутри буфера, включая ноль байт на конце; data: доступен bytes, null только при bytes=0. Провайдер обязан скопировать до возврата.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для чужого/истёкшего/потерянного токена, диапазона или data; статус провайдера. Ноль байт — no-op.

[Объявление](../include/flashvm/graphics_device.h#L154).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_upload` | function | [include/flashvm/graphics_device.h:154](../include/flashvm/graphics_device.h#L154) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
