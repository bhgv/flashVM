# fvm_graphics_program_get_sampler_state2

[Русский](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#samplers-02806) · [Implementation / Реализация](../src/capi/graphics_program_sampler.c)

## Syntax

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_get_sampler_state2(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsSamplerState *out);
```

Copy the effective state. An untouched slot initially uses repeat/repeat, nearest and no mip. A lost and restored context starts with these defaults in every slot.

- `device`: live owning graphics device.
- `slot`: zero-based fs register (0..15; legacy 0..7).
- `out`: writable [FVM_GraphicsSamplerState](../include/flashvm/graphics_sampler.h#L60) initialized with exact struct_size.

[FVM_OK](../include/flashvm/flashvm.h#L44) copies state, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects bad pointer/size/range, [FVM_ERROR](../include/flashvm/flashvm.h#L45) if lost, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for constrained high slot. Output unchanged on failure.

Since 0.2806. Link FlashVM; synchronous C89/C++98 owner-thread call, no reentry, no pointer retained. Does not advertise Standard to AS3 or certify GPU capability.

## Example

```c
/* Assume valid initialized inputs and outputs. */
if (fvm_graphics_program_get_sampler_state2(device, 15, &state) != FVM_OK)
{
    /* Handle error. */
}
```

[Legacy API](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE.md) ·
[Executable test](../tests/graphics_program_agal2_samplers.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_get_sampler_state2` | function | [include/flashvm/graphics_program2.h:149](../include/flashvm/graphics_program2.h#L149) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
