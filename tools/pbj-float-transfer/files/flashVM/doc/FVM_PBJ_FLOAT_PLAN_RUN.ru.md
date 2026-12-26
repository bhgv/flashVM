# fvm_pbj_float_plan_run

[English](FVM_PBJ_FLOAT_PLAN_RUN.md) · [План PBJ](PBJ_FLOAT_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_float/README.ru.md)

Заголовок: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Библиотека: flashvm. C90 / C++98; с версии 0.2585.

```c
FVM_Result fvm_pbj_float_plan_run(const FVM_PbjFloatPlan *plan,
                                 const float *input, size_t input_count,
                                 float *output, size_t output_count);
```

Выполнить один отсчёт. **plan:** обязательный живой неизменяемый план, заимствован. **input/input_count:** массив конечных float-ячеек вызывающего, порядок объявлений и выбранных каналов R/G/B/A, точное число из info; NULL только при нуле. **output/output_count:** записываемый массив, точное число выходов 1–4, пакованные каналы объявления. Вход и выход могут пересекаться, оба массива доступны. **Результат:** FVM_OK, FVM_INVALID_ARGUMENT для NULL/неверной арности/неконечного входа, FVM_ERROR для деления на ноль/выхода арифметики за диапазон. Неподдерживаемый код недостижим после допуска плана; защитный FVM_UNSUPPORTED при обнаружении. При ошибке выход не меняется; нет выделения, callbacks, I/O хоста или общего буфера. Параллельные вызовы одного плана допустимы с независимыми выходами; не уничтожать при работающих читателях.
