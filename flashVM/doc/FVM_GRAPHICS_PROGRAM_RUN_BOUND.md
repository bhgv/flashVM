# fvm_graphics_program_run_bound

[Русский](FVM_GRAPHICS_PROGRAM_RUN_BOUND.ru.md) · [Programs](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

## Syntax

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_run_bound(FVM_GraphicsDevice *device, FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out);
```

Evaluate one invocation using the selected program and context bank.
Both input and output structures must have exact ABI sizes. For vertex,
copy `inputs->attributes`; for fragment, copy `inputs->varyings`.
Ignore caller constants, use the device's current vertex or fragment
constants instead. The evaluator writes `out` only on success.
Return [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) without a binding, [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) on device loss,
and [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid structures, stage or arithmetic.
Like the explicit-handle evaluator, this is a CPU reference, not a draw:
no interpolation, framebuffer modification or GPU submission. [tex](GRAPHICS_TEX_PROGRAM.md) uses the current device texture slots.

See also: [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.md) · [fvm_graphics_program_get_bound](FVM_GRAPHICS_PROGRAM_GET_BOUND.md) · [fvm_graphics_program_set_constants](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:100](../include/flashvm/graphics_program.h#L100) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:106](../include/flashvm/graphics_program.h#L106) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:130](../include/flashvm/graphics_program.h#L130) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:119](../include/flashvm/graphics_program.h#L119) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:32](../include/flashvm/graphics_program.h#L32) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:43](../include/flashvm/graphics_program.h#L43) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:23](../include/flashvm/graphics_program.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
