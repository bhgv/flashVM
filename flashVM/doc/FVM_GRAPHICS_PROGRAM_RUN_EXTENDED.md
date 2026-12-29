# fvm_graphics_program_run_extended (0.2800)

[Русский](FVM_GRAPHICS_PROGRAM_RUN_EXTENDED.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#vc-02800) ·
[Legacy invocation](FVM_GRAPHICS_PROGRAM_RUN.md)

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_run_extended(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs,
    const FVM_GraphicsShaderConstantBank *bank, FVM_GraphicsShaderOutputs *out);
```

Evaluate a ready owner-device program in the reference CPU evaluator.
Device/handle/stage select the same admitted immutable stage as
[fvm_graphics_program_run](../include/flashvm/graphics_program.h#L122). Supply separate, borrowed exact-size input,
constant bank and output records. Initialize each struct_size to sizeof
the record. Attributes and varyings come from inputs; inputs.constants
is ignored. Set the bank rows needed by the shader, using finite float4
values. Only read lanes are inspected. The explicit bank holds 250 rows;
the admitted stage independently limits readable registers (128/28 for
AGAL1, 250/64 in the native AGAL2 subset). No implicit promotion.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes the complete output. Invalid token, stage, null or
wrong-size record, out-of-range or nonfinite reads give
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). A not-yet-uploaded program returns [FVM_ERROR](../include/flashvm/flashvm.h#L45).
Sampler/provider errors propagate from the common evaluator. Output is
unchanged on failure. No records are retained, allocated or modified
except successful output publication. Owner thread only; no GPU or raster
submission. The original C ABI records remain unchanged.

[Implementation](../src/capi/graphics_program_execute.c) ·
[C90 regression](../tests/graphics_program_agal2_vertex_constants.c).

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
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderConstantBank` | struct | [include/flashvm/graphics_program.h:129](../include/flashvm/graphics_program.h#L129) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:34](../include/flashvm/graphics_program.h#L34) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
