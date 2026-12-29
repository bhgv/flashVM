# fvm_graphics_program_run

[Русский](FVM_GRAPHICS_PROGRAM_RUN.ru.md) · [AGAL](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

## Syntax

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out);
```

Evaluate one invocation of a previously uploaded vertex or fragment plan.

- `device`, `handle`: live same-device program.
- `stage`: [FVM_GRAPHICS_SHADER_VERTEX](../include/flashvm/graphics_program.h#L27) or [FVM_GRAPHICS_SHADER_FRAGMENT](../include/flashvm/graphics_program.h#L28).
- `inputs`: exact-size [FVM_GraphicsShaderInputs](../include/flashvm/graphics_program.h#L34), caller-owned finite float registers. Only read lanes are inspected.
- `out`: exact-size [FVM_GraphicsShaderOutputs](../include/flashvm/graphics_program.h#L45), copied only on success.

[FVM_OK](../include/flashvm/flashvm.h#L44) returns op/oc, vertex varying values or discard with zero values. [FVM_ERROR](../include/flashvm/flashvm.h#L45) for empty program; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid handle, stage, records, nonfinite input, undefined arithmetic or overflow. No allocation, GPU or rasterization. [tex](GRAPHICS_AGAL_TEXTURE.md) uses the bound texture slots via synchronous reads; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for an empty required slot, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for absent read capability; provider errors propagate unchanged. Binary32 registers, double intermediate computation, not a GPU precision oracle.

Owner thread only; synchronous, no transfer of device ownership. Native C API since v0.2690; not tied to a SWF version.

## Example

```c
fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output);
```

The complete tutorial checks return status and destroys the device.

0.2800: AGAL2 reads outside these 128 input constants are rejected even if the shader was admitted. For the full bank see [fvm_graphics_program_run_extended](FVM_GRAPHICS_PROGRAM_RUN_EXTENDED.md).

Since 0.2804 this old record ABI rejects possible reads/writes of v8/v9 before invocation. Use the complete [new interface](FVM_GRAPHICS_PROGRAM_RUN2.md) for those plans. The selected banks are borrowed for the synchronous owner-thread call.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_run` | function | [include/flashvm/graphics_program.h:122](../include/flashvm/graphics_program.h#L122) |
| `fvm_graphics_program_run_extended` | function | [include/flashvm/graphics_program.h:142](../include/flashvm/graphics_program.h#L142) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:28](../include/flashvm/graphics_program.h#L28) |
| `FVM_GRAPHICS_SHADER_VERTEX` | enum constant | [include/flashvm/graphics_program.h:27](../include/flashvm/graphics_program.h#L27) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:34](../include/flashvm/graphics_program.h#L34) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
