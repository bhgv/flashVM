# fvm_graphics_device_get_stencil

[Русский](FVM_GRAPHICS_DEVICE_GET_STENCIL.ru.md) · [Stencil](GRAPHICS_STENCIL.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_get_stencil(const FVM_GraphicsDevice *device,
    FVM_GraphicsStencilState *out);
```

Copy the accepted state of both faces, reference, read and write masks. Caller sets out->struct_size to sizeof([`FVM_GraphicsStencilState`](../include/flashvm/graphics_stencil.h#L45)); out must be writable and not null. A null or wrong-size output returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). No pointer to internal state escapes. Failed calls leave out unchanged. The snapshot describes current settings, not pixel values; read_reference_depth copies actual D24S8 bytes.

The device is borrowed, live, configured with the common reference D24S8 attachment, and accessed on the owner thread. Returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) on success, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid pointers/arguments, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) if D24S8 is absent, or the device/surface error if unconfigured or lost. No allocation, blocking, provider dispatch, present or implicit drawing. Successful reconfigure and loss reset settings; failed configure retains them. This is a common CPU reference contract, not yet GPU compatibility. See [runnable C90 tutorial](../examples/embedding/graphics_depth/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_get_stencil` | function | [include/flashvm/graphics_stencil.h:79](../include/flashvm/graphics_stencil.h#L79) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
| `FVM_GraphicsStencilState` | struct | [include/flashvm/graphics_stencil.h:45](../include/flashvm/graphics_stencil.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
