# fvm_graphics_device_lose

[Русский](FVM_GRAPHICS_DEVICE_LOSE.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Explicitly lose the context and invalidate all resources.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_lose(FVM_GraphicsDevice *device);
```

Library: flashvm.

## Parameters, ownership and limits

device: live owner. Releases each buffer, drops both images, then invokes provider lose. Dimensions and logical bytes zero; retained token sequence never rewinds. Repeated loss is a no-op.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null. Native release callbacks are non-failing by contract.

[Declaration](../include/flashvm/graphics_device.h#L170).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_lose` | function | [include/flashvm/graphics_device.h:170](../include/flashvm/graphics_device.h#L170) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:40](../src/capi/graphics_device_internal.h#L40) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
