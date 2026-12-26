# fvm_pbj_float_grid_run

[Русский](FVM_PBJ_FLOAT_GRID_RUN.ru.md) · [Grid contract](PBJ_GRID.md)

```c
#include "flashvm/pbj_grid.h"
FVM_Result fvm_pbj_float_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const float *input, size_t input_count,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *opaque,
    size_t *completed);
```

- plan: live immutable float plan; grid: positive width and height, optional coordinate index (or FVM_PBJ_GRID_NO_COORDINATE), origin and step.
- input_count/output_count: exact counted cells. Coordinates occupy two adjacent input cells. input may be NULL only if input_count is zero; output is required.
- poll: optional callback before each sample, receives opaque, completed samples and total. Return FVM_OK to continue or a failure to stop. Do not mutate/free plan, grid or buffers inside the callback.
- completed: optional output count in samples (not cells), unchanged for invalid shape/count arguments. Must not overlap inputs or output.
- Result: FVM_OK on full completion; invalid argument for shape/count, numerical/callback failure otherwise. Output prefix is committed by sample, remainder remains unchanged. Use private staging for a whole-target transaction.

[Source regression](../tests/pbj_grid.c) · [Runnable example](../examples/embedding/pbj_grid/main.c).
