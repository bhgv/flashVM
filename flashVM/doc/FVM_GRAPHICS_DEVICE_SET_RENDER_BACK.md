# fvm_graphics_device_set_render_back

[Русский](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.ru.md) · [Concept](GRAPHICS_RENDER_TARGET.md) · [Tutorial](../examples/embedding/graphics_draw/README.md)

```c
#include <flashvm/graphics_target.h>
FVM_Result fvm_graphics_device_set_render_back(FVM_GraphicsDevice *device);
```

Library: flashvm. Borrow the configured active device on its owner thread.
End the current texture scope; release its temporary D24S8 and multisample color storage and restore the
backbuffer pipeline/stencil. Texture color already resides in the texture.
Do not present, copy color, call the provider, consume an attached texture
token or transfer ownership. Idempotent on an already selected backbuffer.

[FVM_OK](../include/flashvm/flashvm.h#L44) on success,
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) on null,
[FVM_ERROR](../include/flashvm/flashvm.h#L45) while lost/unconfigured.
[Select a texture](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.md) to start the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_set_render_back` | function | [include/flashvm/graphics_target.h:45](../include/flashvm/graphics_target.h#L45) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
