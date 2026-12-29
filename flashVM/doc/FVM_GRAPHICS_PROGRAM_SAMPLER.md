# fvm_graphics_program_sampler

[Русский](FVM_GRAPHICS_PROGRAM_SAMPLER.ru.md) · [AGAL tex](GRAPHICS_AGAL_TEXTURE.md) · [Example](../examples/actionscript/swf13_stage3d_draw/README.md)

```c
#include "flashvm/graphics_program.h"
FVM_Result fvm_graphics_program_sampler(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, unsigned int slot, unsigned int *out_faces, FVM_GraphicsSamplerState *out);
```

Copy immutable sampler metadata of an uploaded same-device program, slot 0..7. Both output pointers must be writable and nonoverlapping; initialize out->struct_size to exact size. [FVM_OK](../include/flashvm/flashvm.h#L44) writes faces (1 or 6) and address/filter/mip state. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) if slot unused; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) invalid token/slot/pointers/size; [FVM_ERROR](../include/flashvm/flashvm.h#L45) empty program. Both outputs unchanged on failure. Bias is per-instruction, not a slot field. No allocation, callback, binding change or GPU work. Owner thread; independent of live texture binding.

**0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.md) — SWF24/FP13, independent axes for 2D; dynamic setSamplerStateAt and GPU remain open.

**0.2780:** [Native fs state](GRAPHICS_PROGRAM_SAMPLER_STATE.md) — bank, ignoresampler, unified preflight/work; AS3 admission remains open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:178](../include/flashvm/graphics_program.h#L178) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
