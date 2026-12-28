# fvm_graphics_texture_bind

[Русский](FVM_GRAPHICS_TEXTURE_BIND.ru.md) · [Texture slots](GRAPHICS_TEX_PROGRAM.md) · [Get binding](FVM_GRAPHICS_TEXTURE_GET_BINDING.md)

## Syntax

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture);
```

Link the FlashVM library. Selects a live 2D/cube texture for one fragment
register without drawing or uploading.

| Parameter | Meaning |
| --- | --- |
| device | Existing owner-thread device, borrowed. |
| slot | Zero-based fragment sampler slot, 0..7. |
| texture | Same-device live texture token, or zero owner and token to unbind. |

[FVM_OK](../include/flashvm/flashvm.h#L44) changes exactly the selected slot. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects null
device, invalid slot, non-texture, foreign or expired token. [FVM_ERROR](../include/flashvm/flashvm.h#L45)
indicates a lost device. All errors leave the slot unchanged.
No allocation or provider callback; synchronous, owner thread only. The slot
is weak; disposal or context loss clears every matching slot. Binding does not
retain device storage or change its size.

## Example

```c
FVM_GraphicsHandle none = {0, 0};
if (fvm_graphics_texture_bind(device, 7, texture) == FVM_OK)
{
    /* Run the linked fragment plan using fs7. */
    fvm_graphics_texture_bind(device, 7, none);
}
```

See the [complete C90 test](../tests/graphics_tex_program.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_texture.h:100](../include/flashvm/graphics_texture.h#L100) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
