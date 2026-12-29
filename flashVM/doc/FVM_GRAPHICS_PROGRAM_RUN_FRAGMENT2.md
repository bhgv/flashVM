# fvm_graphics_program_run_fragment2

[Русский](FVM_GRAPHICS_PROGRAM_RUN_FRAGMENT2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#mrt-results-02816) · [Source / Исходник](../src/capi/graphics_program_fragment.inc)

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_run_fragment2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle,
    const FVM_GraphicsShaderInputs2 *inputs,
    FVM_GraphicsShaderFragmentOutputs2 *out);
```

Uses the given live program and explicit constants. Effective sampler overrides apply only if this program is bound. Synchronous owner-thread call (since 0.2816). Both input and output records must have exact struct_size. Only actually read input lanes must be finite.

- colors_written: bit n indicates oc[n], n=0..3. All unused colors are zero.
- depth_written: nonzero if od.x is present. depth is the raw finite value, not clamped D24.
- discarded: nonzero on KIL; all colors, masks and depth zero.
- [FVM_OK](../include/flashvm/flashvm.h#L44) publishes the complete record. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers wrong sizes, invalid handle, nonfinite reads/domain errors. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for derivative plans requiring raster context. Unavailable device/binding and provider errors propagate; output unchanged on every failure.

No target writes; explicit TEX uses LOD zero plus bias. Single-color output APIs do not truncate MRT or depth. No guest or GPU admission implied.

[Other invocation](FVM_GRAPHICS_PROGRAM_RUN_BOUND_FRAGMENT2.md) · [Executable regression](../tests/graphics_program_agal2_mrt.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_run_fragment2` | function | [include/flashvm/graphics_program2.h:75](../include/flashvm/graphics_program2.h#L75) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderFragmentOutputs2` | struct | [include/flashvm/graphics_program2.h:58](../include/flashvm/graphics_program2.h#L58) |
| `FVM_GraphicsShaderInputs2` | struct | [include/flashvm/graphics_program2.h:21](../include/flashvm/graphics_program2.h#L21) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
