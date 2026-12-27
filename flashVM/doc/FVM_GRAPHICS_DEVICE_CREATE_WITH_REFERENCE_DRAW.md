# fvm_graphics_device_create_with_reference_draw

[Русский](FVM_GRAPHICS_DEVICE_CREATE_WITH_REFERENCE_DRAW.ru.md) · [Concept](GRAPHICS_DRAW.md)

## Syntax

```c
#include <flashvm/graphics_draw.h>
FVM_Result fvm_graphics_device_create_with_reference_draw(
    const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend,
    const FVM_GraphicsPipelineBackend *pipeline, const FVM_GraphicsGeometryBackend *geometry,
    const FVM_GraphicsReferenceDrawBackend *draw, void *state, FVM_GraphicsDevice **out);
```

Create a device whose provider implements the existing
[geometry contract](FVM_GRAPHICS_DEVICE_CREATE_WITH_GEOMETRY.md) and the extra
reference surface table. `draw` must have exact struct_size,
[FVM_GRAPHICS_REFERENCE_DRAW_ABI](../include/flashvm/graphics_draw.h#L14), read_back and replace_back callbacks.
Both receive exactly width * height * 4 bytes, straight RGBA8, row-major top
row first. read_back copies to borrowed caller memory and preserves it on error;
replace_back atomically replaces provider back bytes and preserves them on error.
Neither presents or reenters the device/VM. The tables are copied; state
ownership transfers only on [FVM_OK](../include/flashvm/flashvm.h#L44). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects incompatible
tables; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) means allocation failed. Out and ownership remain
unchanged on failure. The pipeline extension is optional. CPU enables this
extension through [create_cpu](FVM_GRAPHICS_DEVICE_CREATE_CPU.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_with_reference_draw` | function | [include/flashvm/graphics_draw.h:42](../include/flashvm/graphics_draw.h#L42) |
| `FVM_GRAPHICS_REFERENCE_DRAW_ABI` | macro / define | [include/flashvm/graphics_draw.h:14](../include/flashvm/graphics_draw.h#L14) |
| `FVM_GraphicsBackend` | struct | [include/flashvm/graphics_device.h:74](../include/flashvm/graphics_device.h#L74) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_GraphicsGeometryBackend` | struct | [include/flashvm/graphics_vertex.h:25](../include/flashvm/graphics_vertex.h#L25) |
| `FVM_GraphicsPipelineBackend` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_GraphicsReferenceDrawBackend` | struct | [include/flashvm/graphics_draw.h:27](../include/flashvm/graphics_draw.h#L27) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
