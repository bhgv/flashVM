# fvm_graphics_device_create_with_pipeline

[Русский](FVM_GRAPHICS_DEVICE_CREATE_WITH_PIPELINE.ru.md) · [Graphics device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md).

Create a device with a separate optional pipeline provider ABI.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_create_with_pipeline(const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend, const FVM_GraphicsPipelineBackend *pipeline, void *state, FVM_GraphicsDevice **out);
```

Library: flashvm.

## Parameters, ownership and limits

config: exact limits; backend: existing ABI v1; pipeline: exact version/size with configure_state callback. Both tables copied, same opaque state transfers once on success. out: writable device pointer; ownership/out unchanged on failure.

One owner thread; no recursive callback entry. This is a native state contract, not Stage3D drawing/pipeline yet: no shaders, depth attachment, physical GPU or Adobe API parity claim.

## Returns and errors

FVM_OK, FVM_INVALID_ARGUMENT, FVM_OUT_OF_MEMORY; no provider callback during creation.

[Declaration](../include/flashvm/graphics_device.h#L327).
