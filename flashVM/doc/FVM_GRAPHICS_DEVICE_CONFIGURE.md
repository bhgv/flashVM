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

device: active device. width/height: positive pixels, at most 4096 each. Each image is packed RGBA8; charges 8*width*height logical bytes for both. Existing buffers remain live. A successful color-only configure releases any [D24S8 attachment](GRAPHICS_DEPTH.md).

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid dimensions or null; [FVM_ERROR](../include/flashvm/flashvm.h#L45) if lost; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) over budget; provider errors leave prior state.

[Declaration](../include/flashvm/graphics_device.h#L128).

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_configure` | function | [include/flashvm/graphics_device.h:128](../include/flashvm/graphics_device.h#L128) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
