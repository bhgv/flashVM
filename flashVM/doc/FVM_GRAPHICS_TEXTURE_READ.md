# fvm_graphics_texture_read

[Русский](FVM_GRAPHICS_TEXTURE_READ.ru.md) · [RGBA8](GRAPHICS_TEXTURE.md) · [RTT](GRAPHICS_RENDER_TEXTURE.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_read(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, unsigned int face, unsigned int level, void *rgba, size_t bytes);
```

Copy exactly one face/mip of a live same-device RGBA8 texture into writable caller storage. face and level zero-based, bytes must equal the queried subresource size. No row padding, ownership transfer or allocation. Device owner only, synchronous, no re-entry. [FVM_OK](../include/flashvm/flashvm.h#L44) copies packed RGBA8; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects token, range, null or wrong byte count; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) if read callback absent. Provider errors returned unchanged. All failures preserve output by geometry callback contract. Does not sample, draw, present, convert format or update texture.

RGBA16F requires [fvm_graphics_texture_read_half](FVM_GRAPHICS_TEXTURE_READ_HALF.md); passing a valid half span to the legacy read returns [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_read` | function | [include/flashvm/graphics_texture.h:143](../include/flashvm/graphics_texture.h#L143) |
| `fvm_graphics_texture_read_half` | function | [include/flashvm/graphics_texture_half.h:48](../include/flashvm/graphics_texture_half.h#L48) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
