# fvm_pbj_number_plan_run

[English](FVM_PBJ_NUMBER_PLAN_RUN.md) · [Руководство](PBJ_NUMBER_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_number/README.ru.md)

Заголовок: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h).

Выполнить один отсчёт. Входы double с длиной сохраняют точные signed32; float-каналы округляются в binary32. Выход — float-массив с длиной. Текстурный план требует функцию выборки; частичной записи нет.

[Исходник](../src/capi/pbj_float_eval.c).

## Синтаксис и параметры

```c
FVM_Result fvm_pbj_number_plan_run(const FVM_PbjFloatPlan *plan,
    const double *input, size_t input_count, FVM_PbjSampleFunction sample,
    void *sample_opaque, float *output, size_t output_count);
```

- **plan:** действующий заимствованный неизменяемый числовой план (допустим и прежний float-план).
- **input / input_count:** точное число из info; NULL допустим только при нуле. Double-ячейки int/bool требуют целое в диапазоне signed32, сырые значения bool сохраняются. Ячейки float/матриц конечны, в диапазоне float; при преобразовании округляются в binary32. Все входы читаются до записи выхода.
- **sample / sample_opaque:** принадлежащие вызывающему callback семплера и его контекст; обязательны при объявленных текстурах в части callback. См. [контракт семплера](PBJ_SAMPLE_PLAN.ru.md). Вызовы синхронные и лишь для выбранных инструкций.
- **output / output_count:** обязательный записываемый массив упакованных float, точная длина из info; публикация только после успеха полного отсчёта.

## Результат и конкурентность

[FVM_OK](../include/flashvm/flashvm.h#L44) — полная запись; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверное число, указатель или числовая ячейка; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — отсутствие обязательного семплера или защитный отказ неизвестной операции; [FVM_ERROR](../include/flashvm/flashvm.h#L45) — арифметическая ошибка; ошибки callback передаются вызывающему. При отказе выход неизменен. Нет динамического выделения, обращения к объектам VM и выделенного потока. Параллельное чтение одного плана требует независимых выходов и потокобезопасных callback/контекстов; план и заимствованные данные живут до возврата.

Библиотека flashvm, C90/C++98, с v0.2604. Для нескольких отсчётов см. [сетку](FVM_PBJ_NUMBER_GRID_RUN.ru.md).

Исключение только для доказанно нечитаемой арифметики из синтетических ячеек: [контракт дополнения](PBJ_SAMPLE_PLAN.ru.md).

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
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../include/flashvm/pbj_number_plan.h#L37) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjSampleFunction` | callback typedef | [include/flashvm/pbj_sample_plan.h:23](../include/flashvm/pbj_sample_plan.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
