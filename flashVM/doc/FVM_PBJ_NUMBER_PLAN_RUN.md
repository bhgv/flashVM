# fvm_pbj_number_plan_run

[Русский](FVM_PBJ_NUMBER_PLAN_RUN.ru.md) · [Guide](PBJ_NUMBER_PLAN.md) · [Tutorial](../examples/embedding/pbj_number/README.md)

Header: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h).

Execute one sample. Counted double inputs preserve exact signed32, while float lanes round to binary32. The output is a counted float array. A textured plan requires a valid callback; no partial sample is written.

[Source](../src/capi/pbj_float_eval.c).

## Syntax and parameters

```c
FVM_Result fvm_pbj_number_plan_run(const FVM_PbjFloatPlan *plan,
    const double *input, size_t input_count, FVM_PbjSampleFunction sample,
    void *sample_opaque, float *output, size_t output_count);
```

- **plan:** live, borrowed immutable numeric plan (also accepts legacy float plans).
- **input / input_count:** exactly the count from plan info; NULL only when zero. Double cells for int/bool must be integral and within signed32, preserving raw bool integers. Float/matrix cells must be finite and within float range; conversion rounds to binary32. All are read before any output write.
- **sample / sample_opaque:** caller-owned sampler and opaque pointer; required if the plan declares textures. See [sampler contract](PBJ_SAMPLE_PLAN.md). Calls occur synchronously only for selected instructions.
- **output / output_count:** required writable packed float cells, exact count from info; no publication until the complete sample succeeds.

## Results and concurrency

[FVM_OK](../include/flashvm/flashvm.h#L44) writes the complete output; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid count, pointer or numeric cell; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) rejects missing required sampler or defensive unsupported operations; arithmetic failure returns [FVM_ERROR](../include/flashvm/flashvm.h#L45); callback errors are propagated. Output remains unchanged on failure. No dynamic allocation, VM object access or independent worker is introduced. Parallel reads of the same immutable plan require independent output buffers and thread-safe callbacks/userdata; the plan and all borrowed data must remain valid through return.

Library: flashvm, C90/C++98, since v0.2604. For many samples see [grid run](FVM_PBJ_NUMBER_GRID_RUN.md).

The only arithmetic exception is proven unread synthetic padding: see the [padding contract](PBJ_SAMPLE_PLAN.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../include/flashvm/pbj_number_plan.h#L37) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjSampleFunction` | callback typedef | [include/flashvm/pbj_sample_plan.h:23](../include/flashvm/pbj_sample_plan.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
