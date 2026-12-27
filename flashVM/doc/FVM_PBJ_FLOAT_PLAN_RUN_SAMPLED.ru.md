# fvm_pbj_float_plan_run_sampled

[English](FVM_PBJ_FLOAT_PLAN_RUN_SAMPLED.md) · [Руководство](PBJ_SAMPLE_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_sample_plan/README.ru.md)

Заголовок: [flashvm/pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h).

Выполнить один конечный float-отсчёт со счётными входом и выходом. Текстурный план требует функцию выборки хоста, получающую индекс, фильтр, координаты и точное число каналов. Вернуть [FVM_OK](../include/flashvm/flashvm.h#L44) только после заполнения конечных значений; ошибки передаются, результат неизменен. Без вызовов AS и общих регистров.

Проверка физического дополнения выполняется при построении плана: только доказанно нечитаемые ошибки арифметики в полностью синтетических каналах преобразуются в конечный ноль. См. [контракт](PBJ_SAMPLE_PLAN.ru.md). Ошибки функций выборки не подавляются.

[Исходник](../src/capi/pbj_float_eval.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_float_plan_run_sampled` | function | [include/flashvm/pbj_sample_plan.h:49](../include/flashvm/pbj_sample_plan.h#L49) |
<!-- source-links:end -->
