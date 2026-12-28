# fvm_graphics_texture_get_binding

[Русский](FVM_GRAPHICS_TEXTURE_GET_BINDING.ru.md) · [Bind](FVM_GRAPHICS_TEXTURE_BIND.md)

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_get_binding(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle *out);
```

Link FlashVM. `device` is borrowed from the owner thread; `slot` is fs0..fs7
(0..7); `out` points to writable caller-owned handle storage. [FVM_OK](../include/flashvm/flashvm.h#L44) copies
the current token. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means empty; [FVM_ERROR](../include/flashvm/flashvm.h#L45) means device lost;
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) means null device/out or bad slot. No error writes out.
Synchronous, no allocation or callbacks. A copied token is borrowed, not
retained; disposal/context loss invalidates it. Do not dereference owner
or transfer it to another device.

```c
FVM_GraphicsHandle selected;
if (fvm_graphics_texture_get_binding(device, 7, &selected) == FVM_OK)
{
    /* Query its immutable layout or sample it. */
}
```

[Full test](../tests/graphics_tex_program.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_get_binding` | function | [include/flashvm/graphics_texture.h:108](../include/flashvm/graphics_texture.h#L108) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
