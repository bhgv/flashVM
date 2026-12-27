# fvm_graphics_device_readback

[Русский](FVM_GRAPHICS_DEVICE_READBACK.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Copy the presented front surface into host memory.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_readback(FVM_GraphicsDevice *device, void *pixels, size_t capacity);
```

Library: flashvm.

## Parameters, ownership and limits

device: configured device. pixels: writable destination. capacity: at least width*height*4 bytes; copies exactly that many bytes packed RGBA8, top row first, straight alpha. No ownership transfer.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK; FVM_INVALID_ARGUMENT for null/short output; FVM_ERROR when lost/unconfigured; provider errors preserve destination by contract.

[Declaration](../include/flashvm/graphics_device.h#L144).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_readback` | function | [include/flashvm/graphics_device.h:144](../include/flashvm/graphics_device.h#L144) |
<!-- source-links:end -->
