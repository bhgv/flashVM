# fvm_graphics_texture_sample_cube

[Русский](FVM_GRAPHICS_TEXTURE_SAMPLE_CUBE.ru.md) · [RGBA8](GRAPHICS_SAMPLER.md) · [C89](../examples/embedding/graphics_textures/README.md)

```c
#include "flashvm/graphics_sampler.h"
FVM_Result fvm_graphics_texture_sample_cube(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture, double x, double y, double z, double lod, const FVM_GraphicsSamplerState *sampler, float out[FVM_GRAPHICS_SAMPLE_COMPONENTS]);
```

Sample a live six-face cube from a finite nonzero XYZ direction; both address selectors must be CLAMP. Face projection, explicit LOD and edge policy are defined by the common contract. Caller supplies writable four-float output. [FVM_OK](../include/flashvm/flashvm.h#L44) writes normalized RGBA for byte textures, native floating-point RGBA for RGBA16F; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid input, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) or provider error propagates without changing output. Only the owner thread, synchronous, no allocation or cross-face filtering.

Since 0.2822 the same function accepts native RGBA16F, returning finite unclamped values: up to eight 8-byte provider reads, no byte normalization. [Contract](GRAPHICS_TEXTURE.md#rgba16f-storage-02822).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_SAMPLE_COMPONENTS` | macro / define | [include/flashvm/graphics_sampler.h:14](../include/flashvm/graphics_sampler.h#L14) |
| `fvm_graphics_texture_sample_cube` | function | [include/flashvm/graphics_sampler.h:99](../include/flashvm/graphics_sampler.h#L99) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
