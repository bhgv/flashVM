# fvm_graphics_buffer_read_elements

[Русский](FVM_GRAPHICS_BUFFER_READ_ELEMENTS.ru.md) · [Geometry](GRAPHICS_VERTEX.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

## Syntax

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_buffer_read_elements(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, size_t start, size_t count, void *dst, size_t bytes);
```

Copy complete elements of a live typed buffer from `device`. `handle` must be
its VERTEX_F32 or INDEX_U16 token. `start` is the zero-based source element index,
`count` is the number of elements, and `bytes` must equal count times the immutable stride
(see [buffer_info](FVM_GRAPHICS_BUFFER_INFO.md)). `dst` points to exactly that writable
span; zero count permits null, including at the one-past-end position.

[FVM_OK](../include/flashvm/flashvm.h#L44) means synchronous copy in little-endian wire order; no provider pointer escapes.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects RAW, stale/foreign tokens, loss, shape/range/size or null
nonempty destination. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) means there is no geometry callback for a nonzero read.
Provider errors propagate; the contract preserves dst on failure. Zero-size reads do not invoke
the provider. Owner thread only; callback can block. No allocation, conversion or draw.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_read_elements` | function | [include/flashvm/graphics_vertex.h:54](../include/flashvm/graphics_vertex.h#L54) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
