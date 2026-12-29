# fvm_graphics_device_set_render_texture

[Русский](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.ru.md) · [Concept](GRAPHICS_RENDER_TARGET.md) · [Tutorial](../examples/embedding/graphics_draw/README.md)

```c
#include <flashvm/graphics_target.h>
FVM_Result fvm_graphics_device_set_render_texture(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, int with_depth);
```

Library: flashvm. Borrow the active configured owner-thread device and its
live RGBA8/RGBA16F texture handle. `face` is zero for 2D or 0..5 for cube,
`with_depth` is exactly 0 or 1. No ownership transfers. Select mip zero (one sample; see [multisample variant](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.md));
the temporary D24S8 (four bytes per pixel, depth one, stencil zero) is
charged against retained device bytes. No provider callback or guest reentry.
The previous selected scope remains intact if any validation or allocation fails.

[FVM_OK](../include/flashvm/flashvm.h#L44): selection successful.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): null device, invalid depth flag,
foreign/stale/wrong-kind texture or bad face.
[FVM_ERROR](../include/flashvm/flashvm.h#L45): lost/unconfigured device.
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): missing reference surface,
geometry-read or pipeline extension. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46):
attachment budget or allocation fails. No blocking I/O is performed.

Scope semantics and limitations: [reference target](GRAPHICS_RENDER_TARGET.md).
To restore the backbuffer explicitly call
[fvm_graphics_device_set_render_back](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.md).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826) — CPU only. The output texture retains its own physical format.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_set_render_back` | function | [include/flashvm/graphics_target.h:45](../include/flashvm/graphics_target.h#L45) |
| `fvm_graphics_device_set_render_texture` | function | [include/flashvm/graphics_target.h:35](../include/flashvm/graphics_target.h#L35) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
