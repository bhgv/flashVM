# fvm_graphics_device_set_stencil_reference

[Русский](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.ru.md) · [Stencil model](GRAPHICS_STENCIL.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_set_stencil_reference(FVM_GraphicsDevice *device,
    unsigned int reference, unsigned int read_mask, unsigned int write_mask);
```

Owner-thread synchronous setter. All three values are inclusive 0..255;
native callers with larger values receive INVALID_ARGUMENT without mutation.
Masks affect draw only; attachment clear ignores them. Configuration resets
reference to zero and masks to 255. Setting reference alone does not enable
stencil. OK on success, ERROR if lost/unconfigured, UNSUPPORTED without D24S8,
INVALID_ARGUMENT for null/out-of-range. See
[face actions](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_reference` | function | [include/flashvm/graphics_stencil.h:47](../include/flashvm/graphics_stencil.h#L47) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:41](../src/capi/graphics_device_internal.h#L41) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
