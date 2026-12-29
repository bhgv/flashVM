# fvm_graphics_vertex_get_binding

[English](FVM_GRAPHICS_VERTEX_GET_BINDING.md) · [Geometry](GRAPHICS_VERTEX.ru.md) · [Tutorial](../examples/embedding/graphics_buffers/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_vertex_get_binding(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsVertexBinding *out);
```

Просмотреть вершинный слот (0–7) живого `device`. Установить `out->struct_size`
равным sizeof(*out). При [FVM_OK](../include/flashvm/flashvm.h#L44) выдаются `handle`, смещение `offset` в словах и
`format` как копия слабой привязки. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — привязки нет; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) —
неверный указатель/слот/размер; потеря устройства — [FVM_ERROR](../include/flashvm/flashvm.h#L45). Все ошибки сохраняют out.
Жизнь ресурса не продлевается. Только поток владельца, без callback и выделения.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_vertex_get_binding` | function | [include/flashvm/graphics_vertex.h:94](../include/flashvm/graphics_vertex.h#L94) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsVertexBinding` | struct | [include/flashvm/graphics_vertex.h:73](../include/flashvm/graphics_vertex.h#L73) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
