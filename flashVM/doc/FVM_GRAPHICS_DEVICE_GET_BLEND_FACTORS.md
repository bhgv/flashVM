# fvm_graphics_device_get_blend_factors

[Русский](FVM_GRAPHICS_DEVICE_GET_BLEND_FACTORS.ru.md) · [Reference blend](GRAPHICS_BLEND.md)

```c
#include <flashvm/graphics_blend.h>
FVM_Result fvm_graphics_device_get_blend_factors(const FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactorsState *out);
```

Owner-thread configured reference device. Initialize out->struct_size to sizeof(*out). Copy the enabled flag and both factors; disabled means ONE/ZERO, with the old pipeline blend independently available. OK, INVALID_ARGUMENT for null/wrong size, ERROR for lost/unconfigured or UNSUPPORTED without reference draw. Output unchanged on error.

[fvm_graphics_device_set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_get_blend_factors` | function | [include/flashvm/graphics_blend.h:58](../include/flashvm/graphics_blend.h#L58) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_blend.h:49](../include/flashvm/graphics_blend.h#L49) |
| `FVM_GraphicsBlendFactorsState` | struct | [include/flashvm/graphics_blend.h:28](../include/flashvm/graphics_blend.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:41](../src/capi/graphics_device_internal.h#L41) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
