# fvm_pbj_number_plan_create_profile

[Русский](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.ru.md) · [Guide](PBJ_NUMBER_PLAN.md) · [Tutorial](../examples/embedding/pbj_player10/README.md)

Header: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h). Library: flashvm; C90/C++98, since v0.2613.

Create the immutable mixed-bank numeric plan with explicit compatibility flags. [Source](../src/capi/pbj_float_plan.c).

## Syntax and parameters

```c
FVM_Result fvm_pbj_number_plan_create_profile(const FVM_Pbj *source,
    unsigned int flags, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info);
```

- **source:** live borrowed [PBJ catalogue](FVM_PBJ_OPEN.md). The compiled plan does not borrow its data.
- **flags:** zero selects strict numeric execution; [`FVM_PBJ_NUMBER_SAMPLED`](../include/flashvm/pbj_number_plan.h#L128) admits supported texture sampling; [`FVM_PBJ_NUMBER_ZERO_OUTPUT`](../include/flashvm/pbj_number_plan.h#L129) initializes the selected last output to binary32 zero at the beginning of every sample. Combine flags with bitwise OR. No other bits are valid.
- **out, info:** required writable destinations for an owned plan and its exact cell and operation counts.

## Results and lifetime

[`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes both destinations. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) (including unknown flags, invalid declarations and uninitialized reads), [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) or [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) leave both destinations unchanged. Release the plan with [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.md). Immutable plans can be shared by independent readers, but must outlive them.

ZERO_OUTPUT only initializes the selected declared output lanes; earlier outputs and arbitrary temporary registers still require assignments before reads. The legacy [constructor](FVM_PBJ_NUMBER_PLAN_CREATE.md) remains strict. ShaderJob and ShaderFilter select both flags at the AS3 boundary. Execute with [fvm_pbj_number_plan_run](FVM_PBJ_NUMBER_PLAN_RUN.md) or [fvm_pbj_number_grid_run_range](FVM_PBJ_NUMBER_GRID_RUN_RANGE.md). No GPU or new numerical representation is introduced.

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
| `fvm_pbj_number_grid_run_range` | function | [include/flashvm/pbj_number_plan.h:68](../include/flashvm/pbj_number_plan.h#L68) |
| `fvm_pbj_number_plan_create_profile` | function | [include/flashvm/pbj_number_plan.h:143](../include/flashvm/pbj_number_plan.h#L143) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../include/flashvm/pbj_number_plan.h#L37) |
| `FVM_PBJ_NUMBER_SAMPLED` | macro / define | [include/flashvm/pbj_number_plan.h:128](../include/flashvm/pbj_number_plan.h#L128) |
| `FVM_PBJ_NUMBER_ZERO_OUTPUT` | macro / define | [include/flashvm/pbj_number_plan.h:129](../include/flashvm/pbj_number_plan.h#L129) |
| `FVM_PbjFloatInfo` | struct | [include/flashvm/pbj_float.h:29](../include/flashvm/pbj_float.h#L29) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
