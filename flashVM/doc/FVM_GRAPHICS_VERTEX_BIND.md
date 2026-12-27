# fvm_graphics_vertex_bind

[Русский](FVM_GRAPHICS_VERTEX_BIND.ru.md) · [Geometry](GRAPHICS_VERTEX.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

## Syntax

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_vertex_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle handle, unsigned int offset, FVM_GraphicsVertexFormat format);
```

Set an AGAL vertex input slot of `device`. `slot` is 0–7, `handle` is a live
same-device VERTEX_F32 buffer, `offset` is the number of 32-bit words from the
start of any one vertex, and `format` selects FLOAT_1..FLOAT_4 (1–4 words,
respectively) or BYTES_4 (one word). The complete span must fit the vertex stride.
To unbind, pass an all-zero handle, offset zero and format NONE. No surface or
geometry extension required.

[FVM_OK](../include/flashvm/flashvm.h#L44) commits the new slot; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid slot, type,
foreign/stale token, offset or format; lost device returns [FVM_ERROR](../include/flashvm/flashvm.h#L45).
No change on error. Weak native tokens do not retain resources: disposal/loss
clear matching slots. Reconfiguration and upload preserve bindings.
Owner thread only; no allocation, blocking callback, data conversion or draw.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_vertex_bind` | function | [include/flashvm/graphics_vertex.h:88](../include/flashvm/graphics_vertex.h#L88) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsVertexFormat` | enum | [include/flashvm/graphics_vertex.h:60](../include/flashvm/graphics_vertex.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
