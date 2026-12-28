# fvm_graphics_device_set_pipeline

[Русский](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md) · [Graphics device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md).

Validate and publish a copied native pipeline state.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_pipeline(FVM_GraphicsDevice *device, const FVM_GraphicsPipelineState *state);
```

Library: flashvm.

## Parameters, ownership and limits

device: active configured device admitting the extension. state: exact-size snapshot; viewport positive and inside backbuffer; enabled scissor positive inside backbuffer or canonical all-zero; booleans exactly 0/1; closed cull/blend/compare selectors and RGBA bit mask. Disabled scissor canonicalizes to viewport. Provider callback borrows the canonical copy only until return and must preserve old state on failure. Encoded [blend factor pairs](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md) are admitted only for common-reference draw; its callback receives legacy REPLACE, while the common snapshot retains the actual pair.

One owner thread; no recursive callback entry. This is a native state contract, not Stage3D drawing/pipeline yet: no shaders, depth attachment, physical GPU or Adobe API parity claim.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad input; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for absent extension/provider rejection (CPU depth not implemented); [FVM_ERROR](../include/flashvm/flashvm.h#L45) if lost/unconfigured; other provider error. Previous accepted state unchanged on failure.

[Declaration](../include/flashvm/graphics_device.h#L336).

[culling](FVM_GRAPHICS_DEVICE_SET_CULLING.md) · [color_mask](FVM_GRAPHICS_DEVICE_SET_COLOR_MASK.md) · [scissor_rect](FVM_GRAPHICS_DEVICE_SET_SCISSOR_RECT.md).

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_set_pipeline` | function | [include/flashvm/graphics_device.h:362](../include/flashvm/graphics_device.h#L362) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
