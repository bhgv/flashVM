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

device: active configured device admitting the extension. state: exact-size snapshot; viewport and enabled scissor positive and inside backbuffer; booleans exactly 0/1; closed cull/blend/compare selectors and RGBA bit mask. Disabled scissor canonicalizes to viewport. Provider callback borrows the canonical copy only until return and must preserve old state on failure.

One owner thread; no recursive callback entry. This is a native state contract, not Stage3D drawing/pipeline yet: no shaders, depth attachment, physical GPU or Adobe API parity claim.

## Returns and errors

FVM_OK; FVM_INVALID_ARGUMENT for bad input; FVM_UNSUPPORTED for absent extension/provider rejection (CPU depth not implemented); FVM_ERROR if lost/unconfigured; other provider error. Previous accepted state unchanged on failure.

[Declaration](../include/flashvm/graphics_device.h#L336).
