# fvm_pbj_number_grid_run_affine_range

[Русский](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md) · [Grid guide](PBJ_GRID.md) · [Tutorial](../examples/embedding/pbj_affine_grid/README.md)

Header: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h). Library: flashvm; C90/C++98, since v0.2614.

Execute a bounded contiguous interval in the same complete row-major grid as [fvm_pbj_number_grid_run](FVM_PBJ_NUMBER_GRID_RUN.md). Coordinates, output offsets and polling indices remain absolute; a range crossing a row boundary does not change the coordinate convention. The function owns no persistent state and allocates no memory. A host can retain a detached snapshot and advance separate jobs cooperatively.

Coordinates can therefore be sheared, reflected or rotated without changing the existing grid structure. The [older range API](FVM_PBJ_NUMBER_GRID_RUN_RANGE.md) is the same traversal with both cross increments zero.

## Syntax

```c
FVM_Result fvm_pbj_number_grid_run_affine_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, double x_per_row, double y_per_column,
    const double *input, size_t input_count,
    size_t first, size_t count, FVM_PbjSampleFunction sample, void *sample_opaque,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque,
    size_t *completed);
```

## Parameters

- **plan:** required borrowed immutable plan; includes the exact float and signed32 input arities.
- **grid:** required borrowed full-grid descriptor. Positive width and height in samples; coordinate is the no-coordinate sentinel or two adjacent float input cells. Origin and step are in sample coordinates, exactly as for the whole grid.
- **x_per_row / y_per_column:** cross increments in shader units per row and per column. For absolute column c and row r, x = origin_x + step_x*c + x_per_row*r and y = origin_y + step_y*r + y_per_column*c; each result is converted to binary32 after range validation. Zero cross terms retain the original arithmetic order. When [FVM_PBJ_GRID_NO_COORDINATE](../include/flashvm/pbj_grid.h#L13) is selected, all coordinate coefficients are ignored.
- **input / input_count:** borrowed array of double cells in declaration order, exact plan input count, NULL only when zero. Inputs are copied before the first poll of *each* call. Preserve their original values across calls for one logical execution; do not rely on overlap if a prior call modifies the original inputs.
- **first / count:** zero-based absolute first sample and exact number of samples to run, not float cells. Require first <= width * height and count <= width * height - first. A zero count is legal and calls neither poll nor sample.
- **sample / sample_opaque:** borrowed texture callback and state; required for a textured plan. See [sampler contract](PBJ_SAMPLE_PLAN.md). Keep texture snapshots stable across calls.
- **output / output_count:** required writable full-grid array, exact width * height * plan output arity, checked for overflow. Only successful samples within the requested interval are written.
- **poll / poll_opaque:** optional synchronous work/cancellation callback and borrowed state. Before each sample receives its absolute index and total number of samples in the whole grid. A non-OK result stops the call immediately.
- **completed:** optional separate writable absolute *next* sample index. Set to first before execution, incremented after each committed sample. Unchanged when structural admission fails.

## Returns and lifetimes

[FVM_OK](../include/flashvm/flashvm.h#L44) means all requested samples completed (including an empty interval). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid shape, count, range, coordinate bank or numeric input. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) rejects a missing callback for a textured plan. [FVM_ERROR](../include/flashvm/flashvm.h#L45) indicates numerical failure. Both callbacks' non-OK results propagate. On execution failure the failing sample and unprocessed cells are untouched; cells outside the interval are always untouched. To publish a whole image atomically, keep a private output buffer and discard it after a failed job.

No host or AS callbacks except the supplied sampler and poll. No shared scratch or VM references. The function does not yield by itself; the caller sets a bounded count and returns to its scheduler. Parallel calls are permitted with immutable inputs and separate outputs, or nonoverlapping output intervals and thread-safe callback state. Never destroy the plan or borrowed storage during a call. A resumed range uses the same full grid and stable inputs.

[Implementation](../src/capi/pbj_grid.c) · [Regression](../tests/pbj_grid.c) · [exact integer resume](../tests/pbj_number.c).

For inverse projections or masked sample domains use the [mapped-range C API](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md); hidden samples advance without PBJ execution or texture reads.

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
| `FVM_PBJ_GRID_NO_COORDINATE` | macro / define | [include/flashvm/pbj_grid.h:13](../include/flashvm/pbj_grid.h#L13) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_grid_run_affine_range` | function | [include/flashvm/pbj_number_plan.h:85](../include/flashvm/pbj_number_plan.h#L85) |
| `FVM_PbjFloatGrid` | struct | [include/flashvm/pbj_grid.h:21](../include/flashvm/pbj_grid.h#L21) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_PbjSampleFunction` | callback typedef | [include/flashvm/pbj_sample_plan.h:23](../include/flashvm/pbj_sample_plan.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
