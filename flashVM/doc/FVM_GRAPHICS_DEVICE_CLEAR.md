# fvm_graphics_device_clear

[Русский](FVM_GRAPHICS_DEVICE_CLEAR.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Clear back or the currently selected reference texture face.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);
```

Library: flashvm.

## Parameters, ownership and limits

device: active configured device. color: four unsigned 8-bit straight-alpha channels, passed by value. Does not publish front image.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null, [FVM_ERROR](../include/flashvm/flashvm.h#L45) when lost/unconfigured, provider failure.

[Declaration](../include/flashvm/graphics_device.h#L134).

Operations use the active reference texture face and its separate temporary D24S8 when a texture scope is selected; otherwise they use back. [Reference render target](GRAPHICS_RENDER_TARGET.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_clear` | function | [include/flashvm/graphics_device.h:134](../include/flashvm/graphics_device.h#L134) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
