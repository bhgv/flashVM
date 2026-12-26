# fvm_pbj_float_grid_run_sampled

[Русский](FVM_PBJ_FLOAT_GRID_RUN_SAMPLED.ru.md) · [Guide](PBJ_SAMPLE_PLAN.md) · [Tutorial](../examples/embedding/pbj_sample_plan/README.md)

Header: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Run the same immutable plan over the finite grid. Exact counts and optional coordinate cells follow fvm_pbj_float_grid_run. Sampling and work-poll have separate opaque values. Completed counts committed samples, failure leaves the remaining output intact; callers stage the entire result for whole-job rollback.

[Source](../src/capi/pbj_grid.c).
