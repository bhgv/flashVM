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

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null/short output; [FVM_ERROR](../include/flashvm/flashvm.h#L45) when lost/unconfigured; provider errors preserve destination by contract.

[Declaration](../include/flashvm/graphics_device.h#L144).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_readback` | function | [include/flashvm/graphics_device.h:144](../include/flashvm/graphics_device.h#L144) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
