# fvm_graphics_device_set_stencil_reference

[Русский](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.ru.md) · [Stencil](GRAPHICS_STENCIL.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_set_stencil_reference(FVM_GraphicsDevice *device,
    unsigned int reference, unsigned int read_mask, unsigned int write_mask);
```

Set the low eight bits of reference, read_mask and write_mask; defaults are 0, 255, 255. Both compared values are masked using read_mask. After an action computes a new byte, only write_mask bits replace old S8; zero disables stencil updates. The call leaves both face records and the ordinary pipeline unchanged. It does not modify any pixel.

The device is borrowed, live, configured with the common reference D24S8 attachment, and accessed on the owner thread. Returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) on success, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid pointers/arguments, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) if D24S8 is absent, or the device/surface error if unconfigured or lost. No allocation, blocking, provider dispatch, present or implicit drawing. Successful reconfigure and loss reset settings; failed configure retains them. This is a common CPU reference contract, not yet GPU compatibility. See [runnable C90 tutorial](../examples/embedding/graphics_depth/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_reference` | function | [include/flashvm/graphics_stencil.h:71](../include/flashvm/graphics_stencil.h#L71) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
