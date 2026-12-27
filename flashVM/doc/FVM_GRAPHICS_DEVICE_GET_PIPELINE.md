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

FVM_OK, FVM_INVALID_ARGUMENT for null/wrong-size, FVM_UNSUPPORTED without extension, FVM_ERROR when lost, FVM_NOT_FOUND until set. Output unchanged on all errors.

[Declaration](../include/flashvm/graphics_device.h#L344).
