# fvm_graphics_device_restore

[Русский](FVM_GRAPHICS_DEVICE_RESTORE.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Restore an empty graphics context.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_restore(FVM_GraphicsDevice *device);
```

Library: flashvm.

## Parameters, ownership and limits

device: live owner. Lost device calls restore; success clears lost, no surfaces or old buffers restored. Active device is a no-op. Configure again before clear/present/readback.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK or FVM_INVALID_ARGUMENT for null; provider failure leaves lost.

[Declaration](../include/flashvm/graphics_device.h#L175).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_restore` | function | [include/flashvm/graphics_device.h:175](../include/flashvm/graphics_device.h#L175) |
<!-- source-links:end -->
