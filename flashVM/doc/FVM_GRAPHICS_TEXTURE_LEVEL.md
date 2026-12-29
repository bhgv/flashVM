# fvm_graphics_texture_level

[Русский](FVM_GRAPHICS_TEXTURE_LEVEL.ru.md) · [RGBA8 staging](GRAPHICS_TEXTURE.md) · [Example](../examples/embedding/graphics_textures/README.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_level(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, unsigned int face, unsigned int level, FVM_GraphicsTextureLevel *out);
```

Copy width, height, byte offset and byte size of one zero-based face and mip. Set exact out->struct_size. Invalid index/token/type/output returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); out stays unchanged. No provider callback.

The device and handle are borrowed; call only on the owning thread while the device is live. [FVM_OK](../include/flashvm/flashvm.h#L44) means success. See the runnable example and shared contract for lifetime, bounds and platform availability.

Since 0.2822 RGBA16F uses eight bytes per texel; layout queries report physical byte counts, encoding query returns [FVM_GRAPHICS_TEXTURE_RGBA16F](../include/flashvm/graphics_texture.h#L65). [Contract](GRAPHICS_TEXTURE.md#rgba16f-storage-02822).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:119](../include/flashvm/graphics_texture.h#L119) |
| `FVM_GRAPHICS_TEXTURE_RGBA16F` | enum constant | [include/flashvm/graphics_texture.h:65](../include/flashvm/graphics_texture.h#L65) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureLevel` | struct | [include/flashvm/graphics_texture.h:35](../include/flashvm/graphics_texture.h#L35) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
