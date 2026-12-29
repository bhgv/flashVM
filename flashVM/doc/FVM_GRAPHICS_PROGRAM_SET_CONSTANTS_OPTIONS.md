# fvm_graphics_program_set_constants_options (0.2799)

[Русский](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS_OPTIONS.ru.md) ·
[AGAL2](GRAPHICS_AGAL2.md#fc-02799) ·
[Legacy setter](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md)

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_set_constants_options(
    FVM_GraphicsDevice *device, FVM_GraphicsShaderStage stage,
    unsigned int first, unsigned int count, const float *values,
    size_t value_count, unsigned int flags);
```

Owner-thread transactional float4 upload, same lifetime, exact size and
finite-lane constraints as the legacy setter. `flags` is zero or
[`FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET`](../include/flashvm/graphics_program.h#L87). Vertex bank is 128 (250 with AGAL2_SUBSET since 0.2800);
fragment is 28 with zero flags, or 64 with AGAL2_SUBSET. A zero-count
write may use NULL at the bank end. The opt-in flag on a constrained
device gives [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48); other flag bits are [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).
Loss gives [FVM_ERROR](../include/flashvm/flashvm.h#L45); no rejected range or lane modifies the bank.

No bound program or surface is required. Later AGAL1 programs cannot
read extra registers. Binding/reupload preserves both banks; loss clears
the entire expanded vertex and fragment banks. The ABI structures are unchanged.
This is native resource preparation only, not a Standard-profile claim.

[Source](../src/capi/graphics_program.c) ·
[C90 test](../tests/graphics_program_agal2_constants.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET` | macro / define | [include/flashvm/graphics_program.h:87](../include/flashvm/graphics_program.h#L87) |
| `fvm_graphics_program_set_constants_options` | function | [include/flashvm/graphics_program.h:190](../include/flashvm/graphics_program.h#L190) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
