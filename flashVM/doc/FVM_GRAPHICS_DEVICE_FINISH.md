# fvm_graphics_device_finish

[Русский](FVM_GRAPHICS_DEVICE_FINISH.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Synchronize native provider work.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_finish(FVM_GraphicsDevice *device);
```

Library: flashvm.

## Parameters, ownership and limits

device: active retained device. No backbuffer required. CPU provider is already synchronous; other providers may block for pending work, never enter VM.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null, [FVM_ERROR](../include/flashvm/flashvm.h#L45) when lost, provider status.

[Declaration](../include/flashvm/graphics_device.h#L165).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_finish` | function | [include/flashvm/graphics_device.h:165](../include/flashvm/graphics_device.h#L165) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:41](../src/capi/graphics_device_internal.h#L41) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
