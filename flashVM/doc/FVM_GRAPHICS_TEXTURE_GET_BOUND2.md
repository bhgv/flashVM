# fvm_graphics_texture_get_bound2

[Русский](FVM_GRAPHICS_TEXTURE_GET_BOUND2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#samplers-02806) · [Implementation / Реализация](../src/capi/graphics_texture_binding.c)

## Syntax

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_texture_get_bound2(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle *out);
```

Copy the current weak token from the full native bank. Disposal of a texture clears every binding referring to it; context loss clears all slots.

- `device`: live owning graphics device.
- `slot`: zero-based fs register (0..15; legacy 0..7).
- `out`: writable handle pointer; no allocation/retain.

[FVM_OK](../include/flashvm/flashvm.h#L44) copies the handle; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) if unbound, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid inputs, [FVM_ERROR](../include/flashvm/flashvm.h#L45) if lost, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for high constrained slot. Output unchanged on every failure.

Since 0.2806. Link FlashVM; synchronous C89/C++98 owner-thread call, no reentry, no pointer retained. Does not advertise Standard to AS3 or certify GPU capability.

## Example

```c
/* Assume valid initialized inputs and outputs. */
if (fvm_graphics_texture_get_bound2(device, 15, &texture) != FVM_OK)
{
    /* Handle error. */
}
```

[Legacy API](FVM_GRAPHICS_TEXTURE_GET_BOUND.md) ·
[Executable test](../tests/graphics_program_agal2_samplers.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_get_bound2` | function | [include/flashvm/graphics_program2.h:116](../include/flashvm/graphics_program2.h#L116) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
