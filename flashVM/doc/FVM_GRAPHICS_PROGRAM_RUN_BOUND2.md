# fvm_graphics_program_run_bound2

[Русский](FVM_GRAPHICS_PROGRAM_RUN_BOUND2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#varyings-02804) · [Implementation / Реализация](../src/capi/graphics_program_execute.c)

## Syntax

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_run_bound2(FVM_GraphicsDevice *device, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs2 *inputs, FVM_GraphicsShaderOutputs2 *out);
```

Run one invocation of the selected program with complete varying records.
The selected stage's device-owned constant bank replaces `inputs.constants`.
The actual admitted version controls accessible registers.

- `device`: live owner-thread device with an uploaded bound program.
- `stage`: vertex or fragment enum from graphics_program.h.
- `inputs`: borrowed exact-size [FVM_GraphicsShaderInputs2](../include/flashvm/graphics_program2.h#L21); attributes for vertex, varyings for fragment. Caller constants are ignored.
- `out`: exact-size [FVM_GraphicsShaderOutputs2](../include/flashvm/graphics_program2.h#L32), written only on success.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes a complete result; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means no program selected, [FVM_ERROR](../include/flashvm/flashvm.h#L45) means lost/unready device or program. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers null, wrong-size records, stage or invalid shader inputs. Other sampler/provider statuses propagate. Uses effective sampler state. No rasterization, no GPU submission. Binding and constants are not changed.

Available since 0.2804, C89 header, linked FlashVM library. Synchronous owner-thread call; no device/handle transfer or retention of caller records. No callbacks may re-enter the device. Standard guest and GPU feature admission remain separate.

## Example

```c
/* Prepare explicit input storage. / Подготовить явные входы. */
FVM_GraphicsShaderInputs2 input;
FVM_GraphicsShaderOutputs2 out;
memset(&input, 0, sizeof(input));
input.struct_size = sizeof(input);
out.struct_size = sizeof(out);
if (fvm_graphics_program_run_bound2(device, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) != FVM_OK)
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
| `fvm_graphics_program_run_bound2` | function | [include/flashvm/graphics_program2.h:92](../include/flashvm/graphics_program2.h#L92) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:28](../include/flashvm/graphics_program.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsShaderInputs2` | struct | [include/flashvm/graphics_program2.h:21](../include/flashvm/graphics_program2.h#L21) |
| `FVM_GraphicsShaderOutputs2` | struct | [include/flashvm/graphics_program2.h:32](../include/flashvm/graphics_program2.h#L32) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
