# fvm_pbj_float_grid_run

[Русский](FVM_PBJ_FLOAT_GRID_RUN.ru.md) · [Grid contract](PBJ_GRID.md)

```c
#include "flashvm/pbj_grid.h"
FVM_Result fvm_pbj_float_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const float *input, size_t input_count,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *opaque,
    size_t *completed);
```

- plan: live immutable float plan; grid: positive width and height, optional coordinate index (or [FVM_PBJ_GRID_NO_COORDINATE](../include/flashvm/pbj_grid.h#L13)), origin and step.
- input_count/output_count: exact counted cells. Coordinates occupy two adjacent input cells. input may be NULL only if input_count is zero; output is required.
- poll: optional callback before each sample, receives opaque, completed samples and total. Return [FVM_OK](../include/flashvm/flashvm.h#L44) to continue or a failure to stop. Do not mutate/free plan, grid or buffers inside the callback.
- completed: optional output count in samples (not cells), unchanged for invalid shape/count arguments. Must not overlap inputs or output.
- Result: [FVM_OK](../include/flashvm/flashvm.h#L44) on full completion; invalid argument for shape/count, numerical/callback failure otherwise. Output prefix is committed by sample, remainder remains unchanged. Use private staging for a whole-target transaction.

[Source regression](../tests/pbj_grid.c) · [Runnable example](../examples/embedding/pbj_grid/main.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_float_grid_run` | function | [include/flashvm/pbj_grid.h:57](../include/flashvm/pbj_grid.h#L57) |
| `FVM_PBJ_GRID_NO_COORDINATE` | macro / define | [include/flashvm/pbj_grid.h:13](../include/flashvm/pbj_grid.h#L13) |
| `FVM_PbjFloatGrid` | struct | [include/flashvm/pbj_grid.h:21](../include/flashvm/pbj_grid.h#L21) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
