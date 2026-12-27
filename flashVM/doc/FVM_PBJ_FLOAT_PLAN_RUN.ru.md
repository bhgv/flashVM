# fvm_pbj_float_plan_run

[English](FVM_PBJ_FLOAT_PLAN_RUN.md) · [План PBJ](PBJ_FLOAT_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_float/README.ru.md)

Заголовок: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Библиотека: flashvm. C90 / C++98; с версии 0.2585.

```c
FVM_Result fvm_pbj_float_plan_run(const FVM_PbjFloatPlan *plan,
                                 const float *input, size_t input_count,
                                 float *output, size_t output_count);
```

Выполнить один отсчёт. Исполняется лишь выбранная ветвь; числовые ошибки пропущенных ветвей не возникают. **plan:** обязательный живой неизменяемый план, заимствован. **input/input_count:** массив конечных float-ячеек вызывающего, порядок объявлений и выбранных каналов R/G/B/A, матрицы по столбцам, точное число из info; NULL только при нуле. **output/output_count:** записываемый массив, точное число выходов 1–4, пакованные каналы объявления. Вход и выход могут пересекаться, оба массива доступны. **Результат:** [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для NULL/неверной арности/неконечного входа, [FVM_ERROR](../include/flashvm/flashvm.h#L45) для деления на ноль/выхода арифметики за диапазон. Неподдерживаемый код недостижим после допуска плана; защитный [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) при обнаружении. При ошибке выход не меняется; нет выделения, callbacks, I/O хоста или общего буфера. Параллельные вызовы одного плана допустимы с независимыми выходами; не уничтожать при работающих читателях.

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
| `fvm_pbj_float_plan_run` | function | [include/flashvm/pbj_float.h:57](../include/flashvm/pbj_float.h#L57) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
