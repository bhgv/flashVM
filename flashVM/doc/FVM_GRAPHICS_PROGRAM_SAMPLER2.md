# fvm_graphics_program_sampler2

[Русский](FVM_GRAPHICS_PROGRAM_SAMPLER2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#samplers-02806) · [Implementation / Реализация](../src/capi/graphics_program_sampler.c)

## Syntax

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_sampler2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, unsigned int *out_faces,
    FVM_GraphicsSamplerState *out);
```

Copy the sampler state declared in an uploaded fragment plan, not the mutable device bank. The fragment wire version fixes its accessible range.

- `device`: live owning graphics device.
- `slot`: zero-based fs register (0..15; legacy 0..7).
- `handle`: live ready program of the device.
- `out_faces`: writable count (1 for 2D, 6 for cube).
- `out`: writable sampler record initialized with exact struct_size.

[FVM_OK](../include/flashvm/flashvm.h#L44) copies both results. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for unreferenced valid slot, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid handle/range/pointers/size (AGAL1 rejects 8..15), [FVM_ERROR](../include/flashvm/flashvm.h#L45) for an unready program. Neither output changes on failure.

Since 0.2806. Link FlashVM; synchronous C89/C++98 owner-thread call, no reentry, no pointer retained. Does not advertise Standard to AS3 or certify GPU capability.

## Example

```c
/* Assume valid initialized inputs and outputs. */
if (fvm_graphics_program_sampler2(device, program, 15, &faces, &state) != FVM_OK)
{
    /* Handle error. */
}
```

[Legacy API](FVM_GRAPHICS_PROGRAM_SAMPLER.md) ·
[Executable test](../tests/graphics_program_agal2_samplers.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_sampler2` | function | [include/flashvm/graphics_program2.h:124](../include/flashvm/graphics_program2.h#L124) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
