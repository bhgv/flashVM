# fvm_graphics_sampler_init

[Русский](FVM_GRAPHICS_SAMPLER_INIT.ru.md) · [RGBA8](GRAPHICS_SAMPLER.md) · [C89](../examples/embedding/graphics_textures/README.md)

```c
#include "flashvm/graphics_sampler.h"
FVM_Result fvm_graphics_sampler_init(FVM_GraphicsSamplerState *out);
```

Initialize the complete state, setting exact size, clamp U/V, nearest texel and mip NONE. A null output returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). [FVM_OK](../include/flashvm/flashvm.h#L44) means success. No device or allocation required.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_sampler_init` | function | [include/flashvm/graphics_sampler.h:72](../include/flashvm/graphics_sampler.h#L72) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
