# fvm_pbj_float_grid_run_sampled

[Русский](FVM_PBJ_FLOAT_GRID_RUN_SAMPLED.ru.md) · [Guide](PBJ_SAMPLE_PLAN.md) · [Tutorial](../examples/embedding/pbj_sample_plan/README.md)

Header: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Run the same immutable plan over the finite grid. Exact counts and optional coordinate cells follow [fvm_pbj_float_grid_run](../include/flashvm/pbj_grid.h#L57). Sampling and work-poll have separate opaque values. Completed counts committed samples, failure leaves the remaining output intact; callers stage the entire result for whole-job rollback.

[Source](../src/capi/pbj_grid.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_grid_run` | function | [include/flashvm/pbj_grid.h:57](../include/flashvm/pbj_grid.h#L57) |
| `fvm_pbj_float_grid_run_sampled` | function | [include/flashvm/pbj_sample_plan.h:56](../include/flashvm/pbj_sample_plan.h#L56) |
<!-- source-links:end -->
