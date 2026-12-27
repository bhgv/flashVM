# fvm_pbj_number_plan_create

[Русский](FVM_PBJ_NUMBER_PLAN_CREATE.ru.md) · [Guide](PBJ_NUMBER_PLAN.md) · [Tutorial](../examples/embedding/pbj_number/README.md)

Header: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h).

Compile a checked immutable plan with mixed numerical declarations. A nonzero sampled admits textures. Preserve out and info on failure. Close source after successful compilation.

[Source](../src/capi/pbj_float_plan.c).

## Syntax and parameters

```c
FVM_Result fvm_pbj_number_plan_create(const FVM_Pbj *source, int sampled,
    FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info);
```

- **source:** live, borrowed PBJ record catalogue, validated by [fvm_pbj_open](FVM_PBJ_OPEN.md). Compilation copies the decoded plan; source need not outlive it.
- **sampled:** zero rejects textures and sampling operations; any nonzero value enables the supported sampled-plan subset.
- **out:** required writable pointer to receive the new owned immutable plan. Release with [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.md).
- **info:** required writable structure receiving exact input cell count, output cell count and decoded operation count. Cells are in wire declaration order, then R/G/B/A or column-major matrix order.

## Results and lifetime

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes both outputs; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects missing parameters or malformed/overlapping declarations and invalid dataflow; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) rejects unsupported declarations, instructions or host numeric representation; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) reports an allocation failure. On error neither output changes. No VM objects, callbacks or I/O are involved. A successfully created plan may be shared across reader threads with independent work/output; never free it while a reader is active. The old float constructor continues to reject integer inputs.

See [one-sample run](FVM_PBJ_NUMBER_PLAN_RUN.md) and [grid run](FVM_PBJ_NUMBER_GRID_RUN.md). Library: flashvm; C90/C++98, since v0.2604.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `FVM_PbjFloatInfo` | struct | [include/flashvm/pbj_float.h:29](../include/flashvm/pbj_float.h#L29) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
