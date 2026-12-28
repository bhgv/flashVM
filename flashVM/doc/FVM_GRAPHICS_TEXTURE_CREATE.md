# fvm_graphics_texture_create

[Русский](FVM_GRAPHICS_TEXTURE_CREATE.ru.md) · [RGBA8 staging](GRAPHICS_TEXTURE.md) · [Example](../examples/embedding/graphics_textures/README.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_create(FVM_GraphicsDevice *device, unsigned int width, unsigned int height, unsigned int faces, unsigned int levels, FVM_GraphicsHandle *out);
```

Allocate zero-filled RGBA8 staging. width and height are powers of two 1..2048; faces=1 or 6 (square cube); levels=0 full chain or positive prefix. out receives a new token only on success. Exhausted budget/slots: [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46); invalid dimensions/arguments: [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Lost device fails with [FVM_ERROR](../include/flashvm/flashvm.h#L45).

The device are borrowed; call only on the owning thread while the device is live. [FVM_OK](../include/flashvm/flashvm.h#L44) means success. See the runnable example and shared contract for lifetime, bounds and platform availability.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:52](../include/flashvm/graphics_texture.h#L52) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
