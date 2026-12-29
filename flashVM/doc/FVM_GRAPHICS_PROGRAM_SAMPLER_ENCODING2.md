# fvm_graphics_program_sampler_encoding2

[Русский](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#samplers-02806) · [Implementation / Реализация](../src/capi/graphics_program_sampler.c)

## Syntax

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_sampler_encoding2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, FVM_GraphicsTextureEncoding *out);
```

Copy the logical encoding declared by the fragment sampler (RGBA, DXT1 or DXT5). This is separate from RGBA8 reference storage.

- `device`: live owning graphics device.
- `slot`: zero-based fs register (0..15; legacy 0..7).
- `handle`: ready same-device program.
- `out`: writable encoding pointer.

[FVM_OK](../include/flashvm/flashvm.h#L44) copies the encoding; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) if unreferenced, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad input (including slot outside fragment wire version), [FVM_ERROR](../include/flashvm/flashvm.h#L45) for unready program. Output unchanged on failure.

Since 0.2806. Link FlashVM; synchronous C89/C++98 owner-thread call, no reentry, no pointer retained. Does not advertise Standard to AS3 or certify GPU capability.

## Example

```c
/* Assume valid initialized inputs and outputs. */
if (fvm_graphics_program_sampler_encoding2(device, program, 15, &encoding) != FVM_OK)
{
    /* Handle error. */
}
```

[Legacy API](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING.md) ·
[Executable test](../tests/graphics_program_agal2_samplers.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_sampler_encoding2` | function | [include/flashvm/graphics_program2.h:131](../include/flashvm/graphics_program2.h#L131) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureEncoding` | enum | [include/flashvm/graphics_texture.h:60](../include/flashvm/graphics_texture.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
