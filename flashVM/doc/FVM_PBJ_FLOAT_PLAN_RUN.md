# fvm_pbj_float_plan_run

[Русский](FVM_PBJ_FLOAT_PLAN_RUN.ru.md) · [PBJ plan](PBJ_FLOAT_PLAN.md) · [Tutorial](../examples/embedding/pbj_float/README.md)

Header: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Library: flashvm. C90 / C++98; since 0.2585.

```c
FVM_Result fvm_pbj_float_plan_run(const FVM_PbjFloatPlan *plan,
                                 const float *input, size_t input_count,
                                 float *output, size_t output_count);
```

Execute one sample. Only the selected branch executes; numeric failures in unselected arms are not evaluated. **plan:** required live immutable plan, borrowed. **input/input_count:** caller array of finite float cells, declaration order and selected channels R/G/B/A, matrices in column-major order, exact count from info; NULL only if count is zero. **output/output_count:** writable array, exact output count 1–4, packed declaration lanes. Input may overlap output, both must remain accessible. **Returns:** [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for NULL/incorrect arity/nonfinite inputs, [FVM_ERROR](../include/flashvm/flashvm.h#L45) for division by zero/out-of-range arithmetic. Unsupported opcode is unreachable after plan admission; defensive [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) if encountered. Output unchanged on errors; no allocations, callbacks, host I/O or global scratch. Parallel calls on same plan allowed with independent outputs; never destroy while readers run.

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
| `fvm_pbj_float_plan_run` | function | [include/flashvm/pbj_float.h:57](../include/flashvm/pbj_float.h#L57) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
