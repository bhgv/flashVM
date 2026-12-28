# fvm_graphics_vertex_get_binding

[Русский](FVM_GRAPHICS_VERTEX_GET_BINDING.ru.md) · [Geometry](GRAPHICS_VERTEX.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

## Syntax

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_vertex_get_binding(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsVertexBinding *out);
```

Inspect a vertex slot (0–7) of live `device`. Initialize `out->struct_size`
to sizeof(*out). On [FVM_OK](../include/flashvm/flashvm.h#L44), receive `handle`, word `offset` and `format` as a
copy-only weak binding. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means no binding; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) means
invalid pointer/slot/size; lost device returns [FVM_ERROR](../include/flashvm/flashvm.h#L45). All errors leave out
unchanged. No resource lifetime is extended. Owner thread only, no callback or allocation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_vertex_get_binding` | function | [include/flashvm/graphics_vertex.h:94](../include/flashvm/graphics_vertex.h#L94) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsVertexBinding` | struct | [include/flashvm/graphics_vertex.h:73](../include/flashvm/graphics_vertex.h#L73) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
