# fvm_graphics_buffer_dispose

[Русский](FVM_GRAPHICS_BUFFER_DISPOSE.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Release a same-device buffer once.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_buffer_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);
```

Library: flashvm.

## Parameters, ownership and limits

device: retained owner. handle: live device token. On success logical bytes and slot are released; token never reused on the same retained device.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44) or [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null, foreign, expired or lost handle.

[Declaration](../include/flashvm/graphics_device.h#L160).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_dispose` | function | [include/flashvm/graphics_device.h:160](../include/flashvm/graphics_device.h#L160) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
