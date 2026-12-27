# Exact numeric PBJ inputs

[Русский](PBJ_NUMBER_PLAN.ru.md) · [Float plan](PBJ_FLOAT_PLAN.md) · [ShaderJob](AVM2_SWF10_SHADER_JOB.md)

The [C90 header](../include/flashvm/pbj_number_plan.h) extends the same immutable plan. There is no second decoder, executor or JIT implementation.

- [fvm_pbj_number_plan_create](FVM_PBJ_NUMBER_PLAN_CREATE.md): admits float, matrices and int/bool 1–4 inputs; textures only when sampled != 0. Int/bool require bank bit 0x8000 and the matching lane mask. Declarations must not overlap within a bank; identical indices in different banks are allowed. Output remains float/vector.
- [fvm_pbj_number_plan_run](FVM_PBJ_NUMBER_PLAN_RUN.md): double preserves signed32 exactly. Reject nonfinite, fractional or out-of-range integers before conversion. Bool retains its raw integer; float within binary32 range is rounded. Publish output only on success.
- [fvm_pbj_number_grid_run](FVM_PBJ_NUMBER_GRID_RUN.md): common traversal, input snapshot, float-only coordinate cells, work poll and sample callback. Failed samples and tail remain unmodified; completed identifies finished samples.
- [fvm_pbj_number_grid_run_range](FVM_PBJ_NUMBER_GRID_RUN_RANGE.md): bounded interval in the same full grid for cooperative execution with absolute next index.
- Legacy float constructors still reject integer inputs; legacy runners reject such plans. Release with [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.md).

At the AS3 boundary, finite numeric int/bool cells in the signed16 range truncate toward zero; bool retains the resulting raw integer. Empty/short Arrays and absent own elements supply zero; excess cells are ignored. A replaced or absent ShaderParameter descriptor uses the original metadata (or zero), not its replacement value. Null/undefined in the descriptor's value still restores metadata in FlashVM. Explicit nonnumeric cells, nonfinite and out-of-range values are rejected, without changing the ShaderJob target. The C host still requires exact signed32; the conversion is only at the AS3 boundary. Null-value and out-of-range historical behavior remain to be verified.

Evidence: the pinned historical traces [integer versus bool](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_parameters_int_vs_bool/output.txt), [bool array width](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_parameters_bool/output.txt) and [descriptor replacement](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_shaderdata_setter/output.txt). The separate [reference implementation](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/core/src/pixel_bender.rs) also supplies zero for holes. New FlashVM source-authored regressions check these paths without committing test movies.

[Test](../tests/pbj_number.c) · [C tutorial](../examples/embedding/pbj_number/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_number/README.md).

All register input qualifiers other than 2 use the same normalized [typed descriptor API](FVM_PBJ_PARAMETER_INFO.md), including exact integer and matrix bindings. Multiple float outputs follow the [last output rule](FVM_PBJ_LAST_OUTPUT.md); integer/matrix outputs remain unsupported.

The explicit [profile constructor](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md) can initialize only the selected last output to zero on every sample. AS3 selects this historical profile; the legacy constructor remains strict, and reading arbitrary unset temporaries is still rejected.

[Affine PBJ grid](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) · [Retained Shader painting](AVM2_SWF10_GRAPHICS_SHADER_FILL.md).

The [preparation poll](PBJ_PREPARE_POLL.md) can interrupt compile and padding passes with the same transactional plan ownership as the original entry.

Raw bool inputs are not normalized at the API boundary. The finite CPU [XOR/B2I/ANY/ALL profile](PBJ_FLOAT_PLAN.md) validates canonical 0/1 only when those instructions execute; a noncanonical operand refuses the current sample without publishing it.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_grid_run_range` | function | [include/flashvm/pbj_number_plan.h:68](../include/flashvm/pbj_number_plan.h#L68) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../include/flashvm/pbj_number_plan.h#L37) |
<!-- source-links:end -->
