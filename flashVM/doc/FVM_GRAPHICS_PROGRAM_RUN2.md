# fvm_graphics_program_run2

[Русский](FVM_GRAPHICS_PROGRAM_RUN2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#varyings-02804) · [Implementation / Реализация](../src/capi/graphics_program_execute.c)

## Syntax

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_run2(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs2 *inputs,
    FVM_GraphicsShaderOutputs2 *out);
```

Evaluate one vertex or fragment from an already uploaded program. Unlike the
legacy records, full input contains 250 constant rows, eight attribute rows and
ten varying rows. Both AGAL wire versions are admitted by the same validated plan;
AGAL1 still has its original per-stage resource limits.

- `device`: live owner-thread device.
- `handle`: live uploaded program of that device.
- `stage`: [FVM_GRAPHICS_SHADER_VERTEX](../include/flashvm/graphics_program.h#L27) or [FVM_GRAPHICS_SHADER_FRAGMENT](../include/flashvm/graphics_program.h#L28).
- `inputs`: borrowed [FVM_GraphicsShaderInputs2](../include/flashvm/graphics_program2.h#L20); exact struct_size, float4 rows in register order. For the fragment stage only the admitted 28/64 constant rows are accessible. Only lanes actually read must be finite.
- `out`: writable [FVM_GraphicsShaderOutputs2](../include/flashvm/graphics_program2.h#L31) with exact struct_size. Vertex output contains clip coordinates and ten varying rows; fragment output contains color and discard flag. Unwritten lanes are zero.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes the full record. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects null/wrong-size/stale records, invalid stage, nonfinite reads or arithmetic domain errors. [FVM_ERROR](../include/flashvm/flashvm.h#L45) indicates unavailable or unready state; sampler binding/provider failures propagate. On any failure the full output is unchanged. Uses effective bound sampler state only if the program is currently bound; otherwise its decoded static state. Explicit texture evaluation uses LOD zero plus bias, not raster helpers.

Available since 0.2804, C89 header, linked FlashVM library. Synchronous owner-thread call; no device/handle transfer or retention of caller records. No callbacks may re-enter the device. Standard guest and GPU feature admission remain separate.

## Example

```c
/* Prepare explicit input storage. / Подготовить явные входы. */
FVM_GraphicsShaderInputs2 input;
FVM_GraphicsShaderOutputs2 out;
memset(&input, 0, sizeof(input));
input.struct_size = sizeof(input);
out.struct_size = sizeof(out);
if (fvm_graphics_program_run2(device, program, FVM_GRAPHICS_SHADER_VERTEX, &input, &out) != FVM_OK)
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
| `fvm_graphics_program_run2` | function | [include/flashvm/graphics_program2.h:46](../include/flashvm/graphics_program2.h#L46) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:28](../include/flashvm/graphics_program.h#L28) |
| `FVM_GRAPHICS_SHADER_VERTEX` | enum constant | [include/flashvm/graphics_program.h:27](../include/flashvm/graphics_program.h#L27) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderInputs2` | struct | [include/flashvm/graphics_program2.h:20](../include/flashvm/graphics_program2.h#L20) |
| `FVM_GraphicsShaderOutputs2` | struct | [include/flashvm/graphics_program2.h:31](../include/flashvm/graphics_program2.h#L31) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
