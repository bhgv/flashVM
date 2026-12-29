# fvm_graphics_texture_upload

[Русский](FVM_GRAPHICS_TEXTURE_UPLOAD.ru.md) · [RGBA8 staging](GRAPHICS_TEXTURE.md) · [Example](../examples/embedding/graphics_textures/README.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, unsigned int face, unsigned int level, const void *rgba, size_t bytes);
```

Copy one entire face mip from rgba, exactly width*height*4 packed bytes. Source borrowed only through synchronous return. No conversion. Invalid token, indices, source or size returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) before provider call. Provider errors propagate and must preserve previous data.

The device and handle are borrowed; call only on the owning thread while the device is live. [FVM_OK](../include/flashvm/flashvm.h#L44) means success. See the runnable example and shared contract for lifetime, bounds and platform availability.

RGBA16F requires [fvm_graphics_texture_upload_half](FVM_GRAPHICS_TEXTURE_UPLOAD_HALF.md); passing a valid half span to the legacy upload returns [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_upload` | function | [include/flashvm/graphics_texture.h:133](../include/flashvm/graphics_texture.h#L133) |
| `fvm_graphics_texture_upload_half` | function | [include/flashvm/graphics_texture_half.h:37](../include/flashvm/graphics_texture_half.h#L37) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
