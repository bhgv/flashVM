# Exact numeric PBJ inputs

[Русский](PBJ_NUMBER_PLAN.ru.md) · [Float plan](PBJ_FLOAT_PLAN.md) · [ShaderJob](AVM2_SWF10_SHADER_JOB.md)

The [C90 header](../include/flashvm/pbj_number_plan.h) extends the same immutable plan. There is no second decoder, executor or JIT implementation.

- [fvm_pbj_number_plan_create](FVM_PBJ_NUMBER_PLAN_CREATE.md): admits float, matrices and int/bool 1–4 inputs; textures only when sampled != 0. Int/bool require bank bit 0x8000 and the matching lane mask. Declarations must not overlap within a bank; identical indices in different banks are allowed. Output remains float/vector.
- [fvm_pbj_number_plan_run](FVM_PBJ_NUMBER_PLAN_RUN.md): double preserves signed32 exactly. Reject nonfinite, fractional or out-of-range integers before conversion. Bool retains its raw integer; float within binary32 range is rounded. Publish output only on success.
- [fvm_pbj_number_grid_run](FVM_PBJ_NUMBER_GRID_RUN.md): common traversal, input snapshot, float-only coordinate cells, work poll and sample callback. Failed samples and tail remain unmodified; completed identifies finished samples.
- Legacy float constructors still reject integer inputs; legacy runners reject such plans. Release with [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.md).

AS3 uses the conservative historical subset of exact signed16 values in dense numeric Arrays; null/undefined restores original metadata or zero. The C host accepts full signed32 exactly. AS3 coercion of other types, fractional and out-of-signed16 values is not claimed compatible.

[Test](../tests/pbj_number.c) · [C tutorial](../examples/embedding/pbj_number/README.md) · [AS3 tutorial](../examples/actionscript/swf10_shader_number/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../include/flashvm/pbj_number_plan.h#L37) |
<!-- source-links:end -->
