# fvm_graphics_device_get_pipeline

[Русский](FVM_GRAPHICS_DEVICE_GET_PIPELINE.ru.md) · [Graphics device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md).

Copy the last accepted pipeline snapshot.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_get_pipeline(const FVM_GraphicsDevice *device, FVM_GraphicsPipelineState *out);
```

Library: flashvm.

## Parameters, ownership and limits

device: live retained owner device. out: writable exact struct_size=sizeof(*out). Copy does not invoke provider; configure success, context loss and restore invalidate previous state.

One owner thread; no recursive callback entry. This is a native state contract, not Stage3D drawing/pipeline yet: no shaders, depth attachment, physical GPU or Adobe API parity claim.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null/wrong-size, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) without extension, [FVM_ERROR](../include/flashvm/flashvm.h#L45) when lost, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) until set. Output unchanged on all errors.

[Declaration](../include/flashvm/graphics_device.h#L344).

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_get_pipeline` | function | [include/flashvm/graphics_device.h:370](../include/flashvm/graphics_device.h#L370) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:60](../src/capi/graphics_device_internal.h#L60) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
