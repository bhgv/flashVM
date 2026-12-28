# fvm_graphics_device_set_blend_factors

[Русский](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md) · [Reference blend](GRAPHICS_BLEND.md)

```c
#include <flashvm/graphics_blend.h>
FVM_Result fvm_graphics_device_set_blend_factors(FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactor source, FVM_GraphicsBlendFactor destination);
```

Owner-thread configured reference device. Both factors are closed enum values. No callback or allocation. OK enables explicit RGBA factors; INVALID_ARGUMENT rejects invalid selectors/null, ERROR for lost/unconfigured, UNSUPPORTED without reference draw. No mutation on error.

[fvm_graphics_device_get_blend_factors](FVM_GRAPHICS_DEVICE_GET_BLEND_FACTORS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_get_blend_factors` | function | [include/flashvm/graphics_blend.h:58](../include/flashvm/graphics_blend.h#L58) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_blend.h:49](../include/flashvm/graphics_blend.h#L49) |
| `FVM_GraphicsBlendFactor` | enum | [include/flashvm/graphics_blend.h:14](../include/flashvm/graphics_blend.h#L14) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:41](../src/capi/graphics_device_internal.h#L41) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
