# fvm_graphics_program_run_bound_vertex2

[Русский](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#varyings-02804) · [Implementation / Реализация](../src/capi/graphics_program_execute.c)

## Syntax

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_run_bound_vertex2(FVM_GraphicsDevice *device, size_t vertex, FVM_GraphicsShaderOutputs2 *out);
```

Fetch and evaluate one vertex of the selected program using the existing live
typed vertex-buffer bindings. Unlike the old output, ten varying rows can be returned.

- `device`: live owner-thread device with uploaded bound program.
- `vertex`: zero-based vertex index (elements, not bytes or index-buffer offset). The plan determines required attributes. If no attributes are used, geometry is not required.
- `out`: writable [FVM_GraphicsShaderOutputs2](../include/flashvm/graphics_program2.h#L32); exact struct_size. Full position and varying rows on success.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes the result. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) indicates no program or required attribute binding, [FVM_ERROR](../include/flashvm/flashvm.h#L45) lost/unready state, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) invalid size, range or arithmetic. Buffer/provider read errors propagate, leaving output unchanged. Uses device constants; no index traversal, fragment execution, rasterization or native GPU submission.

Available since 0.2804, C89 header, linked FlashVM library. Synchronous owner-thread call; no device/handle transfer or retention of caller records. No callbacks may re-enter the device. Standard guest and GPU feature admission remain separate.

## Example

```c
FVM_GraphicsShaderOutputs2 out;
out.struct_size = sizeof(out);
if (fvm_graphics_program_run_bound_vertex2(device, 0, &out) != FVM_OK)
{
    /* Handle invocation error. / Обработать ошибку вызова. */
}
```

[Executable tests](../tests/graphics_program_agal2_varyings.c) create/upload/bind and check complete input and output records.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_run_bound_vertex2` | function | [include/flashvm/graphics_program2.h:103](../include/flashvm/graphics_program2.h#L103) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsShaderOutputs2` | struct | [include/flashvm/graphics_program2.h:32](../include/flashvm/graphics_program2.h#L32) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
