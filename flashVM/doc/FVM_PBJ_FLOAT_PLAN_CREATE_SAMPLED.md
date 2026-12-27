# fvm_pbj_float_plan_create_sampled

[Русский](FVM_PBJ_FLOAT_PLAN_CREATE_SAMPLED.ru.md) · [Guide](PBJ_SAMPLE_PLAN.md) · [Tutorial](../examples/embedding/pbj_sample_plan/README.md)

Header: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Build an immutable plan admitting version-1 texture declarations and nearest/linear instructions. The sample destination count must match the declared texture channels or be four (RGBA); unused cells are zero in the finite CPU profile, and the callback count always equals the texture declaration. Coordinates must be initialized. Out and info are unchanged on error. Use [fvm_pbj_float_plan_destroy](../include/flashvm/pbj_float.h#L65) when all readers finish.

[Source](../src/capi/pbj_float_plan.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_create_sampled` | function | [include/flashvm/pbj_sample_plan.h:35](../include/flashvm/pbj_sample_plan.h#L35) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
<!-- source-links:end -->
