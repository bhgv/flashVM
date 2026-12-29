# fvm_graphics_program_set_constants

[Русский](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md) · [Programs](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

## Syntax

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_set_constants(FVM_GraphicsDevice *device, FVM_GraphicsShaderStage stage, unsigned int first, unsigned int count, const float *values, size_t value_count);
```

Copy `count` consecutive float4 registers from `values` into the
selected device bank beginning at register `first` (zero-based).
Vertex has 128 registers; fragment has 28. `value_count` counts floats,
not bytes, and must equal exactly four times `count`. A zero-length
write at or below the bank end may use NULL. Every copied lane must
be finite. Validate the entire range and lane sequence before writing;
wrong stage, range, size, null nonempty source or nonfinite value gives
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47), loss gives [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). Banks are initially zero,
persist through program selection, reupload and surface reconfiguration,
and reset on context loss. No surface, program selection or provider
callback is required. Only the device owner calls this interface.

See also: [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.md) · [fvm_graphics_program_get_bound](FVM_GRAPHICS_PROGRAM_GET_BOUND.md) · [fvm_graphics_program_run_bound](FVM_GRAPHICS_PROGRAM_RUN_BOUND.md).

0.2799: [AGAL2 extended fc bank](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS_OPTIONS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:160](../include/flashvm/graphics_program.h#L160) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:166](../include/flashvm/graphics_program.h#L166) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:201](../include/flashvm/graphics_program.h#L201) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:179](../include/flashvm/graphics_program.h#L179) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
