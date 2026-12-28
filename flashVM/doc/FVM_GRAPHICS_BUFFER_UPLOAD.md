# fvm_graphics_buffer_upload

[Русский](FVM_GRAPHICS_BUFFER_UPLOAD.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Copy a validated byte range into an existing buffer.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_buffer_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, size_t offset, const void *data, size_t bytes);
```

Library: flashvm.

## Parameters, ownership and limits

device: owner device. handle: live token on device. offset/bytes: byte range contained in buffer (including zero at end); data: readable for bytes, null only if bytes=0. Provider must copy before returning.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for foreign/expired/lost handle, invalid range or data; provider status. Zero-length upload is a no-op.

[Declaration](../include/flashvm/graphics_device.h#L154).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_upload` | function | [include/flashvm/graphics_device.h:154](../include/flashvm/graphics_device.h#L154) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
