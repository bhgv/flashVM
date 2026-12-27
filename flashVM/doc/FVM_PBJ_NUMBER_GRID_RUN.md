# fvm_pbj_number_grid_run

[Русский](FVM_PBJ_NUMBER_GRID_RUN.ru.md) · [Guide](PBJ_NUMBER_PLAN.md) · [Tutorial](../examples/embedding/pbj_number/README.md)

Header: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h).

Traverse row-major grid over the same plan. Snapshot inputs before polling, replace two float cells with coordinates if requested, and commit complete samples only. Legacy grid capacity, polling and texture callback contracts apply.

[Source](../src/capi/pbj_grid.c).

## Syntax and parameters

```c
FVM_Result fvm_pbj_number_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const double *input, size_t input_count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed);
```

- **plan / grid:** borrowed live immutable plan and grid specification. Width and height are positive sample counts; coordinate is [FVM_PBJ_GRID_NO_COORDINATE](../include/flashvm/pbj_grid.h#L13) or the index of two adjacent **float-bank** cells; origin and step are in sample coordinates.
- **input / input_count:** exact count from plan info, NULL only when zero. Copied before the first poll; caller changes after the snapshot cannot alter later samples.
- **sample / sample_opaque:** optional borrowed sampling callback and userdata, required callback if textured; same contract as [one-sample run](FVM_PBJ_NUMBER_PLAN_RUN.md).
- **output / output_count:** required writable float array of exactly width * height * plan output cell count, checked for overflow. Output is written row-major.
- **poll / poll_opaque:** optional synchronous work/cancellation callback, invoked before each sample with completed samples and total. Return non-OK to stop; do not destroy or invalidate borrowed data.
- **completed:** optional separate writable count in samples, not cells. Unchanged on structural admission failure, initialized to zero before traversal.

## Results and ownership

[FVM_OK](../include/flashvm/flashvm.h#L44) means all samples committed; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects dimensions, capacity, integer coordinate cells or invalid value; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) rejects missing sampler; [FVM_ERROR](../include/flashvm/flashvm.h#L45) indicates numerical failure. Callback failure propagates. Only the completed prefix is committed; failed sample and remaining tail are untouched. For whole-image atomicity use caller-owned staging. No persistent allocation or separate worker; borrowed plan, grid, output and callback state must remain valid through return. Use independent buffers for parallel calls.

Library: flashvm, C90/C++98, since v0.2604. [Grid contract](PBJ_GRID.md).

[Range execution](FVM_PBJ_NUMBER_GRID_RUN_RANGE.md) retains the full geometry and absolute output positions.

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
| `FVM_PbjFloatGrid` | struct | [include/flashvm/pbj_grid.h:21](../include/flashvm/pbj_grid.h#L21) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_PbjSampleFunction` | callback typedef | [include/flashvm/pbj_sample_plan.h:23](../include/flashvm/pbj_sample_plan.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
