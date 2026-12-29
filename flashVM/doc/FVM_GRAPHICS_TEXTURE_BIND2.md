# fvm_graphics_texture_bind2

[Русский](FVM_GRAPHICS_TEXTURE_BIND2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#samplers-02806) · [Implementation / Реализация](../src/capi/graphics_texture_binding.c)

## Syntax

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_texture_bind2(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture);
```

Bind a live 2D/cube texture to a weak sampler slot. The all-zero handle unbinds; the device never retains an extra resource reference.

- `device`: live owning graphics device.
- `slot`: zero-based fs register (0..15; legacy 0..7).
- `texture`: live texture handle owned by `device`, or both fields zero to unbind. Foreign, disposed and non-texture handles are invalid.

[FVM_OK](../include/flashvm/flashvm.h#L44) sets/removes the binding. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid handle/slot/device; [FVM_ERROR](../include/flashvm/flashvm.h#L45) for lost device; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for high slot on constrained device. Binding unchanged on failure.

Since 0.2806. Link FlashVM; synchronous C89/C++98 owner-thread call, no reentry, no pointer retained. Does not advertise Standard to AS3 or certify GPU capability.

## Example

```c
/* Assume valid initialized inputs and outputs. */
if (fvm_graphics_texture_bind2(device, 15, texture) != FVM_OK)
{
    /* Handle error. */
}
```

[Legacy API](FVM_GRAPHICS_TEXTURE_BIND.md) ·
[Executable test](../tests/graphics_program_agal2_samplers.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_bind2` | function | [include/flashvm/graphics_program2.h:110](../include/flashvm/graphics_program2.h#L110) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
