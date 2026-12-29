# fvm_graphics_device_set_render_texture_multisample

[Русский](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.ru.md) · [Concept](GRAPHICS_MULTISAMPLE.md) · [Tutorial](../examples/embedding/graphics_multisample/README.md)

```c
#include <flashvm/graphics_multisample.h>
FVM_Result fvm_graphics_device_set_render_texture_multisample(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle texture, unsigned int face,
    unsigned int samples, int with_depth);
```

Library: flashvm. Synchronous owner-thread selection on a configured device.

| Parameter | Meaning |
| --- | --- |
| device | Borrowed live device. |
| texture | Same-device live RGBA8/RGBA16F texture handle, borrowed weakly. |
| face | 0 for 2D; 0..5 for cube. Mip zero only. |
| samples | 1, 2, 4, 8; counts > 1 need the built-in CPU provider. |
| with_depth | Exactly 0 or 1. Optional independent D24S8 per sample. |

For a P-pixel face and N samples, additional retained color storage is 4PN (RGBA8) / 8PN (RGBA16F)
bytes when N > 1, plus 4PN for depth/stencil if requested, inside the device
byte limit. The already allocated resolved texture is not duplicated as a
retained single-sample surface. Previous scope allocations are deducted during
preflight. A new scope begins from the resolved texture with fresh depth 1
and stencil 0, inherited non-viewport pipeline state, full viewport, no scissor.
Color samples are lazily expanded from the resolved face on first draw or after
clear/upload to that face. Every successful draw resolves immediately and
retains its sample state until the scope ends; readback of that texture is
RGBA8/RGBA16F. Other faces/mips and the backbuffer are independent.

OK selects the target. INVALID_ARGUMENT for invalid count, flag, handle or
face. ERROR if lost/unconfigured; UNSUPPORTED for missing required reference
callbacks or non-CPU multisampling; OUT_OF_MEMORY for budget/allocation.
Failure preserves the prior scope. No guest reentry or blocking I/O. End the
scope with [fvm_graphics_device_set_render_back](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.md)
or successful present/resize/dispose/loss. A subsequent selection starts new
samples, not persistent depth between scopes. No GPU MSAA, implicit mip
generation or Adobe pixel-equivalence claim.

Count 1 is the legacy [fvm_graphics_device_set_render_texture](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.md).
Query [fvm_graphics_device_reference_samples](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.md)
before reading D24S8. Implementation: [graphics_target.c](../src/capi/graphics_target.c).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826) — CPU only. The output texture retains its own physical format.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:59](../include/flashvm/graphics_multisample.h#L59) |
| `fvm_graphics_device_set_render_back` | function | [include/flashvm/graphics_target.h:45](../include/flashvm/graphics_target.h#L45) |
| `fvm_graphics_device_set_render_texture` | function | [include/flashvm/graphics_target.h:35](../include/flashvm/graphics_target.h#L35) |
| `fvm_graphics_device_set_render_texture_multisample` | function | [include/flashvm/graphics_multisample.h:50](../include/flashvm/graphics_multisample.h#L50) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
