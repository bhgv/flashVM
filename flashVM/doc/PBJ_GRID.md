# Finite float PBJ grid execution

[Русский](PBJ_GRID.ru.md) · [Float plan](PBJ_FLOAT_PLAN.md) · [C API](FVM_PBJ_FLOAT_GRID_RUN.md) · [Tutorial](../examples/embedding/pbj_grid/README.md)

The C90 grid function repeats the existing finite float plan across a
positive width and height in row-major order. It takes one uniform
input array, plus an optional pair of coordinate cells. The caller
specifies coordinate origin and steps; this is not a GPU rasterizer.
A host can implement its coordinate convention without another PBJ
interpreter. The AS3 [ShaderJob adapter](AVM2_SWF10_SHADER_JOB.md)
chooses half-pixel origin and unit steps for this initial CPU profile.

The output has exactly width × height × output arity float cells.
Use the arity returned by [fvm_pbj_float_plan_create](FVM_PBJ_FLOAT_PLAN_CREATE.md).
The function validates all dimensions and multiplication, snapshots
inputs (which may overlap output), and performs no allocation.
Each successful sample is copied to output; a failure leaves the
remaining suffix untouched. An optional poll callback runs before each
sample for host work accounting or cancellation. On execution failure
the optional completed count records the successful prefix.

To make an entire target transactional, run into private staging
storage and publish only on success. A cancellation or numerical
failure must discard that staging buffer. The plan remains reusable,
with private scratch per sample. No implicit textures, integer or
matrix support, GPU, asynchronous event or historical rounding claim.

[Native regression](../tests/pbj_grid.c) builds a two-channel register
copy and verifies row-major coordinates, overlapping input, cancellation,
bad coordinate index, dimension and numerical overflow. The tutorial
builds a constant program in memory with no binary fixture.

For finite RGB/RGBA targets, see the [shared RGBA8 conversion](FVM_PBJ_FLOAT_RGBA8.md).
[Sampled extension](PBJ_SAMPLE_PLAN.md).

## Bounded ranges

[fvm_pbj_number_grid_run_range](FVM_PBJ_NUMBER_GRID_RUN_RANGE.md) executes an exact interval beginning at an absolute index, accepting the full output array. For 130 samples, first/count pairs 0/64, 64/64, 128/2 produce the same result as one whole call. Keep stable inputs and texture snapshots; completed reports the next absolute index. On failure discard private staging if a whole-job transaction is required. This is a cooperative scheduler primitive, not an asynchronous event source. Tests cover a row boundary, cancellation, empty and invalid intervals, callback failure and exact integer inputs.

[Affine PBJ grid](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) · [Retained Shader painting](AVM2_SWF10_GRAPHICS_SHADER_FILL.md).

For inverse projections or masked sample domains use the [mapped-range C API](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md); hidden samples advance without PBJ execution or texture reads.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_number_grid_run_range` | function | [include/flashvm/pbj_number_plan.h:68](../include/flashvm/pbj_number_plan.h#L68) |
<!-- source-links:end -->
