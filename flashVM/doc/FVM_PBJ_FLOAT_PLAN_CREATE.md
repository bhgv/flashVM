# fvm_pbj_float_plan_create

[Русский](FVM_PBJ_FLOAT_PLAN_CREATE.ru.md) · [PBJ plan](PBJ_FLOAT_PLAN.md) · [Tutorial](../examples/embedding/pbj_float/README.md)

Header: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Library: flashvm. C90 / C++98; since 0.2585.

```c
FVM_Result fvm_pbj_float_plan_create(const FVM_Pbj *source,
                                    FVM_PbjFloatPlan **out,
                                    FVM_PbjFloatInfo *info);
```

Compile a live structural PBJ directory to an owned finite float plan. **source:** required borrowed immutable program from [fvm_pbj_open](FVM_PBJ_OPEN.md), valid until return. **out:** required separate writable handle storage. **info:** required separate [FVM_PbjFloatInfo](../include/flashvm/pbj_float.h#L29); input_count/output_count are exact float cell counts, operation_count is the total decoded command count including all branches; bounded structured IF/ELSE/ENDIF are validated by intersection of both register-bank assignment masks. On success both outputs receive owned plan/values; source can immediately be released. Replace previous plan only after safely preserving and releasing it.

**Returns:** [FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for NULL arguments, missing version/output/operation, overlapping declarations or uninitialized register reads/output; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for an unsupported host/format version, type, mask, opcode, register, finite immediate or profile limit; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for allocation failure. On error both outputs unchanged. No I/O, callbacks or VM roots. Synchronous, independent of other plans; shared source reads require source lifetime. Release plan with [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.md).

For multiple supported float outputs, the last output declaration determines output_count and the published cells, regardless of register index. Earlier output declarations must be valid and disjoint, and their cells remain uninitialized until a shader writes them. No implicit reads from earlier outputs. [Shared typed query](FVM_PBJ_LAST_OUTPUT.md).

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
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `FVM_PbjFloatInfo` | struct | [include/flashvm/pbj_float.h:29](../include/flashvm/pbj_float.h#L29) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
