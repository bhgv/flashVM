# fvm_graphics_program_run_bound_vertex

[Русский](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.ru.md) · [Geometry](GRAPHICS_VERTEX.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

## Syntax

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_program_run_bound_vertex(FVM_GraphicsDevice *device,
    size_t vertex, FVM_GraphicsShaderOutputs *out);
```

Evaluate one vertex of the uploaded AGAL1 pair selected on `device`. `vertex`
is its zero-based index in the bound buffers; the admitted plan determines exactly
which va slots are required, not the caller. A program with no attribute reads needs
no geometry extension. The current vc bank is borrowed, with no caller-supplied constants.
Initialize `out->struct_size` to sizeof(*out); [FVM_OK](../include/flashvm/flashvm.h#L44) publishes clip position (op)
and varyings. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means no program or required binding. Invalid out/range
returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); loss/provider/AGAL failures propagate as in
[vertex_read](FVM_GRAPHICS_VERTEX_READ.md) and [program_run](FVM_GRAPHICS_PROGRAM_RUN.md).
Every failure preserves out. Reupload changes required slots; disposing a buffer
invalidates its slot. Owner thread only; synchronous provider reads, bounded stack,
no rasterization, index iteration, fragment invocation or GPU submission.

Since 0.2804 this old record ABI rejects possible reads/writes of v8/v9 before invocation. Use the complete [new interface](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX2.md) for those plans. The selected banks are borrowed for the synchronous owner-thread call.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
