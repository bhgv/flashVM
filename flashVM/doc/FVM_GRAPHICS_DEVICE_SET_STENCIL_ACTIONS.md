# fvm_graphics_device_set_stencil_actions

[Русский](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.ru.md) · [Stencil model](GRAPHICS_STENCIL.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_set_stencil_actions(FVM_GraphicsDevice *device,
    FVM_GraphicsCull faces, FVM_GraphicsCompare compare, FVM_GraphicsStencilAction pass,
    FVM_GraphicsStencilAction depth_fail, FVM_GraphicsStencilAction stencil_fail);
```

Owner-thread synchronous setter for the configured reference D24S8 attachment.
faces is FRONT, BACK or FRONT_AND_BACK (not NONE). compare selects one of the
eight compare selectors. Each action selects one of the eight stencil actions
and is copied. The other face, reference/masks and color/depth state survive.
No allocation or provider callback; failure changes nothing. OK on success,
INVALID_ARGUMENT for invalid selectors/null, ERROR for lost/unconfigured device,
UNSUPPORTED if D24S8 is absent. See [reference masks](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_actions` | function | [include/flashvm/graphics_stencil.h:37](../include/flashvm/graphics_stencil.h#L37) |
| `FVM_GraphicsCompare` | enum | [include/flashvm/graphics_device.h:270](../include/flashvm/graphics_device.h#L270) |
| `FVM_GraphicsCull` | enum | [include/flashvm/graphics_device.h:254](../include/flashvm/graphics_device.h#L254) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:40](../src/capi/graphics_device_internal.h#L40) |
| `FVM_GraphicsStencilAction` | enum | [include/flashvm/graphics_stencil.h:14](../include/flashvm/graphics_stencil.h#L14) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
