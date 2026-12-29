# fvm_graphics_device_create_with_geometry

[Русский](FVM_GRAPHICS_DEVICE_CREATE_WITH_GEOMETRY.ru.md) · [Geometry](GRAPHICS_VERTEX.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

## Syntax

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_device_create_with_geometry(
    const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend,
    const FVM_GraphicsPipelineBackend *pipeline, const FVM_GraphicsGeometryBackend *geometry,
    void *state, FVM_GraphicsDevice **out);
```

Create a device whose provider can copy existing buffer bytes back to the owner.
`config` and `backend` must meet the existing [device contract](FVM_GRAPHICS_DEVICE_CREATE.md).
`pipeline` is null or a valid [pipeline extension](FVM_GRAPHICS_DEVICE_CREATE_WITH_PIPELINE.md).
`geometry` is mandatory, exact-size, ABI [`FVM_GRAPHICS_GEOMETRY_ABI`](../include/flashvm/graphics_vertex.h#L15) and has a non-null
`buffer_read(state, buffer, offset, dst, bytes)` callback. The device validates the
byte offset and length; the callback synchronously copies the exact span from the
borrowed native buffer into caller memory. It must leave the destination and provider
state unchanged on error and must not re-enter VM/device code.

The tables are copied. The opaque `state` transfers only on success, and the device
owns its lifetime until destroy. `out` receives the new device on [FVM_OK](../include/flashvm/flashvm.h#L44);
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects missing/incompatible records, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46)
indicates allocation failure. Ownership and out are unchanged on failure.
All device operations belong to the owner thread; a callback may block during the copy.
Existing ABI v1 providers remain unchanged; CPU enables the extension. No window,
GPU, or drawing is implied.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_with_geometry` | function | [include/flashvm/graphics_vertex.h:40](../include/flashvm/graphics_vertex.h#L40) |
| `FVM_GRAPHICS_GEOMETRY_ABI` | macro / define | [include/flashvm/graphics_vertex.h:15](../include/flashvm/graphics_vertex.h#L15) |
| `FVM_GraphicsBackend` | struct | [include/flashvm/graphics_device.h:94](../include/flashvm/graphics_device.h#L94) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_GraphicsGeometryBackend` | struct | [include/flashvm/graphics_vertex.h:25](../include/flashvm/graphics_vertex.h#L25) |
| `FVM_GraphicsPipelineBackend` | struct | [include/flashvm/graphics_device.h:360](../include/flashvm/graphics_device.h#L360) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
