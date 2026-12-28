# fvm_graphics_texture_dispose

[Русский](FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md) · [RGBA8 staging](GRAPHICS_TEXTURE.md) · [Example](../examples/embedding/graphics_textures/README.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);
```

Synchronously release the live staging resource and expire token. Foreign, ordinary-buffer, expired or lost handle: [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). No guest pointer or buffer data is returned; repeat is an invalid token.

The device and handle are borrowed; call only on the owning thread while the device is live. [FVM_OK](../include/flashvm/flashvm.h#L44) means success. See the runnable example and shared contract for lifetime, bounds and platform availability.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:128](../include/flashvm/graphics_texture.h#L128) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
