# fvm_graphics_device_configure

[Русский](FVM_GRAPHICS_DEVICE_CONFIGURE.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Replace the back and front images atomically.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_configure(FVM_GraphicsDevice *device, unsigned int width, unsigned int height);
```

Library: flashvm.

## Parameters, ownership and limits

device: active device. width/height: positive pixels, at most 4096 each. Each image is packed RGBA8; charges 8*width*height logical bytes for both. Existing buffers remain live.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK; FVM_INVALID_ARGUMENT for invalid dimensions or null; FVM_ERROR if lost; FVM_OUT_OF_MEMORY over budget; provider errors leave prior state.

[Declaration](../include/flashvm/graphics_device.h#L128).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_configure` | function | [include/flashvm/graphics_device.h:128](../include/flashvm/graphics_device.h#L128) |
<!-- source-links:end -->
