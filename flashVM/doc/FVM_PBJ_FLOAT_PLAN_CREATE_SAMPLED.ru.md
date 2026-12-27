# fvm_pbj_float_plan_create_sampled

[English](FVM_PBJ_FLOAT_PLAN_CREATE_SAMPLED.md) · [Руководство](PBJ_SAMPLE_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_sample_plan/README.ru.md)

Заголовок: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Построить неизменяемый план с объявлениями текстур версии 1 и командами nearest/linear. Число каналов назначения совпадает с объявлением текстуры либо равно четырём (RGBA); в конечном CPU-профиле хвост нулевой, число каналов callback всегда соответствует объявлению текстуры. Координаты инициализированы. При ошибке out и info неизменны. Освободить через [fvm_pbj_float_plan_destroy](../include/flashvm/pbj_float.h#L65) после всех читателей.

[Исходник](../src/capi/pbj_float_plan.c).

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
