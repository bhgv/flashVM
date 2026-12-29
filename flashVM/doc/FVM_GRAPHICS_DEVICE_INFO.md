# fvm_graphics_device_info

[Русский](FVM_GRAPHICS_DEVICE_INFO.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Observe published scalar state without provider calls.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_info(const FVM_GraphicsDevice *device, FVM_GraphicsDeviceInfo *out);
```

Library: flashvm.

## Parameters, ownership and limits

device: live retained device. out: initialise struct_size=sizeof(*out). Copies lost, width/height in pixels, buffers, used_bytes, present_id; no raw provider handles.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44) or [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null/wrong-size; no output modification on error.

[Declaration](../include/flashvm/graphics_device.h#L121).

[fvm_graphics_device_memory](FVM_GRAPHICS_DEVICE_MEMORY.md)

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
