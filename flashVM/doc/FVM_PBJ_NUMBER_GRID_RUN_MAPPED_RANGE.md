# fvm_pbj_number_grid_run_mapped_range

[Русский](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.ru.md) · [Grid guide](PBJ_GRID.md) · [Tutorial](../examples/actionscript/swf10_shader_projective/README.md)

Header: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h). Library: flashvm; C90/C++98, since v0.2615.

Execute a bounded contiguous interval in the same complete row-major grid as [fvm_pbj_number_grid_run](FVM_PBJ_NUMBER_GRID_RUN.md). Coordinates, output offsets and polling indices remain absolute; a range crossing a row boundary does not change the coordinate convention. The function owns no persistent state and allocates no memory. A host can retain a detached snapshot and advance separate jobs cooperatively.

Instead of using affine increments, a required external coordinate map can implement a projective inverse or a different sampling domain, while explicitly hiding points. No managed references are needed. [Affine grid](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) is a separate fast path.

## Syntax

```c
FVM_Result fvm_pbj_number_grid_run_mapped_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, FVM_PbjGridCoordinateMap map, void *map_opaque,
    const double *input, size_t input_count,
    size_t first, size_t count, FVM_PbjSampleFunction sample, void *sample_opaque,
    float *output, size_t output_count, unsigned char *valid, size_t valid_count,
    FVM_PbjGridPoll poll, void *poll_opaque,
    size_t *completed);
```

## Parameters

- **plan:** required borrowed immutable plan; includes the exact float and signed32 input arities.
- **grid:** required borrowed full-grid descriptor. Positive width and height in samples; coordinate is the no-coordinate sentinel or two adjacent float input cells. Origin and step are ignored for this mapped variant.
- **map / map_opaque:** required synchronous coordinate callback and borrowed state. Signature: [FVM_Result](../include/flashvm/flashvm.h#L42) (*)(void *, size_t column, size_t row, double *x, double *y). Absolute grid column/row. [FVM_OK](../include/flashvm/flashvm.h#L44) supplies finite binary32-representable coordinates when requested; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) commits hidden sample (all float output lanes zero, mask zero) without running PBJ/sampler. Other results stop. Called after poll even for a uniform-only grid; all original affine coefficients ignored.
- **input / input_count:** borrowed array of double cells in declaration order, exact plan input count, NULL only when zero. Inputs are copied before the first poll of *each* call. Preserve their original values across calls for one logical execution; do not rely on overlap if a prior call modifies the original inputs.
- **first / count:** zero-based absolute first sample and exact number of samples to run, not float cells. Require first <= width * height and count <= width * height - first. A zero count is legal and calls neither poll nor sample.
- **sample / sample_opaque:** borrowed texture callback and state; required for a textured plan. See [sampler contract](PBJ_SAMPLE_PLAN.md). Keep texture snapshots stable across calls.
- **output / output_count:** required writable full-grid array, exact width * height * plan output arity, checked for overflow. Only successful samples within the requested interval are written.
- **valid / valid_count:** required separate writable byte mask, exact width*height. 1 for a successful evaluated sample, 0 for hidden. Do not overlap mask with output, inputs, completed or other borrowed data. Only committed samples are written.
- **poll / poll_opaque:** optional synchronous work/cancellation callback and borrowed state. Before each sample receives its absolute index and total number of samples in the whole grid. A non-OK result stops the call immediately.
- **completed:** optional separate writable absolute *next* sample index. Set to first before execution, incremented after each committed sample. Unchanged when structural admission fails.

## Returns and lifetimes

[FVM_OK](../include/flashvm/flashvm.h#L44) means all requested samples completed (including an empty interval). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid shape, count, range, coordinate bank or numeric input. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) rejects a missing callback for a textured plan. [FVM_ERROR](../include/flashvm/flashvm.h#L45) indicates numerical failure. Non-OK callback results propagate except [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) from the coordinate mapper. On execution failure the failing sample and unprocessed cells are untouched; cells outside the interval are always untouched. To publish a whole image atomically, keep a private output buffer and discard it after a failed job.

No host or AS callbacks except the supplied mapper, sampler and poll. No shared scratch or VM references. The function does not yield by itself; the caller sets a bounded count and returns to its scheduler. Parallel calls are permitted with immutable inputs and separate outputs, or nonoverlapping output intervals and thread-safe callback state. Never destroy the plan or borrowed storage during a call. A resumed range uses the same full grid and stable inputs and map.

[Implementation](../src/capi/pbj_grid.c) · [Regression](../tests/pbj_grid.c) · [exact integer resume](../tests/pbj_number.c).

Hidden samples count as completed and never call the texture sampler. A successful mapper does not write output directly; if evaluation fails, both the mask and output at that sample remain untouched. Map and poll must not modify the plan, grid or borrowed buffers.

[Runnable C90 tutorial](../examples/embedding/pbj_affine_grid/README.md): reuse the same plan with a rational map and one hidden sample.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_grid_run_mapped_range` | function | [include/flashvm/pbj_number_plan.h:120](../include/flashvm/pbj_number_plan.h#L120) |
| `FVM_PbjFloatGrid` | struct | [include/flashvm/pbj_grid.h:21](../include/flashvm/pbj_grid.h#L21) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjGridCoordinateMap` | callback typedef | [include/flashvm/pbj_number_plan.h:101](../include/flashvm/pbj_number_plan.h#L101) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_PbjSampleFunction` | callback typedef | [include/flashvm/pbj_sample_plan.h:23](../include/flashvm/pbj_sample_plan.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
