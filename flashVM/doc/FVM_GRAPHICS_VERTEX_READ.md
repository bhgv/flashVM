# fvm_graphics_vertex_read

[Русский](FVM_GRAPHICS_VERTEX_READ.ru.md) · [Geometry](GRAPHICS_VERTEX.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

## Syntax

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_vertex_read(FVM_GraphicsDevice *device,
    size_t vertex, unsigned int mask, FVM_GraphicsShaderInputs *out);
```

Read one zero-based `vertex` from the currently bound slots of `device`.
`mask` has bit i for va[i] (0–7); zero reads none. Validate the entire selection
before callbacks: each selected slot must exist and contain that vertex. Initialize
`out->struct_size` to sizeof(*out). [FVM_OK](../include/flashvm/flashvm.h#L44) replaces only attributes; constants and
varyings are preserved. Missing components and unselected slots default to (0,0,0,1).
Float lanes use exact binary32 bit copies on admitted little/big endian hosts.
BYTES_4 maps the ascending wire bytes to xyzw, each divided by 255.
Nonfinite bits are retained; the AGAL evaluator rejects nonfinite read lanes.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects pointer/size/mask/range; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means missing
selected slot; [FVM_ERROR](../include/flashvm/flashvm.h#L45) means lost device or propagated provider error;
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) means unsupported float format or missing geometry callback.
Other provider errors propagate. Outputs remain unchanged on every failure, even a
late callback failure. Owner thread only, bounded stack scratch, synchronous callback.
No draw, no GPU submission. Native byte order is specified here; exact Adobe BYTES_4
channel order and default lane comparison remain to be verified.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_vertex_read` | function | [include/flashvm/graphics_vertex.h:110](../include/flashvm/graphics_vertex.h#L110) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:32](../include/flashvm/graphics_program.h#L32) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
