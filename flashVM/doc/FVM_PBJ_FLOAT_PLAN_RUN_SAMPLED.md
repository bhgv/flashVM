# fvm_pbj_float_plan_run_sampled

[Русский](FVM_PBJ_FLOAT_PLAN_RUN_SAMPLED.ru.md) · [Guide](PBJ_SAMPLE_PLAN.md) · [Tutorial](../examples/embedding/pbj_sample_plan/README.md)

Header: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Run one finite float sample with counted inputs and outputs. A textured plan requires a host sampling callback receiving index, filter, coordinates and exact channel count. Return [FVM_OK](../include/flashvm/flashvm.h#L44) only after filling finite values; errors propagate and the result remains unchanged. No AS callbacks or shared registers.

Physical padding is analyzed when the plan is constructed: only provably unread arithmetic errors in wholly synthetic lanes become finite zero. See the [contract](PBJ_SAMPLE_PLAN.md). Sampling callback errors are never suppressed.

[Source](../src/capi/pbj_float_eval.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_float_plan_run_sampled` | function | [include/flashvm/pbj_sample_plan.h:49](../include/flashvm/pbj_sample_plan.h#L49) |
<!-- source-links:end -->
