# fvm_graphics_sampler_init

[English](FVM_GRAPHICS_SAMPLER_INIT.md) · [RGBA8](GRAPHICS_SAMPLER.ru.md) · [C89](../examples/embedding/graphics_textures/README.ru.md)

```c
#include "flashvm/graphics_sampler.h"
FVM_Result fvm_graphics_sampler_init(FVM_GraphicsSamplerState *out);
```

Инициализирует полное состояние: точный размер, clamp U/V, ближайший тексель и mip NONE. Null возвращает [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). [FVM_OK](../include/flashvm/flashvm.h#L44) — успех. Не нужны устройство и выделение памяти.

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
