# fvm_graphics_device_get_blend_factors

[English](FVM_GRAPHICS_DEVICE_GET_BLEND_FACTORS.md) · [Эталонное смешивание](GRAPHICS_BLEND.ru.md)

```c
#include <flashvm/graphics_blend.h>
FVM_Result fvm_graphics_device_get_blend_factors(const FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactorsState *out);
```

Настроенное эталонное устройство в потоке владельца. Задать out->struct_size равным sizeof(*out). Копируются enabled и оба фактора; disabled означает ONE/ZERO, старый blend pipeline читается отдельно. OK, INVALID_ARGUMENT при null/неверном размере, ERROR для lost/ненастроенного, UNSUPPORTED без reference draw. При отказе выход неизменен.

[fvm_graphics_device_set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md).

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
