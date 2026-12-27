# fvm_graphics_device_present

[Русский](FVM_GRAPHICS_DEVICE_PRESENT.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Publish the back image for readback.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_present(FVM_GraphicsDevice *device);
```

Library: flashvm.

## Parameters, ownership and limits

device: active configured device. Synchronous invocation; CPU provider keeps the back image. present_id increments only on success and wraps 4294967295 to 1; counts successful presents for device lifetime.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK, FVM_INVALID_ARGUMENT for null, FVM_ERROR while lost/unconfigured, provider error.

[Declaration](../include/flashvm/graphics_device.h#L139).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_present` | function | [include/flashvm/graphics_device.h:139](../include/flashvm/graphics_device.h#L139) |
<!-- source-links:end -->
