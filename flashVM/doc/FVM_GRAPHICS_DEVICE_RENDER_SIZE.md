# fvm_graphics_device_render_size

[Русский](FVM_GRAPHICS_DEVICE_RENDER_SIZE.ru.md) · [Target scope](GRAPHICS_RENDER_TARGET.md) · [Example](../examples/embedding/graphics_draw/README.md)

```c
#include <flashvm/graphics_target.h>
FVM_Result fvm_graphics_device_render_size(const FVM_GraphicsDevice *device,
    unsigned int *width, unsigned int *height);
```

Library: flashvm. Borrow the configured owner-thread device and two distinct writable pointers `width` and `height`. Return the complete active target extent in pixels (backbuffer or mip zero of the selected texture face), independent of viewport and scissor. No device mutation or provider call. [`FVM_OK`](../include/flashvm/flashvm.h#L44) writes both outputs; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) indicates null or aliasing pointers; [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) indicates a lost or unconfigured device. Errors preserve both outputs. No blocking I/O. For presented front dimensions use [fvm_graphics_device_info](FVM_GRAPHICS_DEVICE_INFO.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_info` | function | [include/flashvm/graphics_device.h:141](../include/flashvm/graphics_device.h#L141) |
| `fvm_graphics_device_render_size` | function | [include/flashvm/graphics_target.h:54](../include/flashvm/graphics_target.h#L54) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
