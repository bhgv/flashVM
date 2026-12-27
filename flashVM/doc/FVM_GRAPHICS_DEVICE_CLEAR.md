# fvm_graphics_device_clear

[Русский](FVM_GRAPHICS_DEVICE_CLEAR.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Clear the back image only.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);
```

Library: flashvm.

## Parameters, ownership and limits

device: active configured device. color: four unsigned 8-bit straight-alpha channels, passed by value. Does not publish front image.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK, FVM_INVALID_ARGUMENT for null, FVM_ERROR when lost/unconfigured, provider failure.

[Declaration](../include/flashvm/graphics_device.h#L134).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear` | function | [include/flashvm/graphics_device.h:134](../include/flashvm/graphics_device.h#L134) |
<!-- source-links:end -->
