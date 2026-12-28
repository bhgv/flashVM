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

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46); no provider callback during creation.

[Declaration](../include/flashvm/graphics_device.h#L327).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_with_pipeline` | function | [include/flashvm/graphics_device.h:328](../include/flashvm/graphics_device.h#L328) |
| `FVM_GraphicsBackend` | struct | [include/flashvm/graphics_device.h:74](../include/flashvm/graphics_device.h#L74) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:40](../src/capi/graphics_device_internal.h#L40) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_GraphicsPipelineBackend` | struct | [include/flashvm/graphics_device.h:308](../include/flashvm/graphics_device.h#L308) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
