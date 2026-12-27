# fvm_pbj_number_plan_create

[English](FVM_PBJ_NUMBER_PLAN_CREATE.md) · [Руководство](PBJ_NUMBER_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_number/README.ru.md)

Заголовок: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h).

Скомпилировать неизменяемый проверенный план со смешанными числовыми объявлениями. Ненулевое sampled разрешает текстуры. При отказе out и info неизменны. После успеха закрыть source.

[Исходник](../src/capi/pbj_float_plan.c).

## Синтаксис и параметры

```c
FVM_Result fvm_pbj_number_plan_create(const FVM_Pbj *source, int sampled,
    FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info);
```

- **source:** действующий заимствованный каталог записей PBJ, проверенный [fvm_pbj_open](FVM_PBJ_OPEN.ru.md). Компиляция копирует декодированный план; каталог не обязан жить столько же, сколько план.
- **sampled:** ноль запрещает текстуры и выборки; любое ненулевое значение разрешает поддержанное подмножество sampled-плана.
- **out:** обязательный записываемый указатель для нового неизменяемого плана. Вызывающий владеет им и освобождает через [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md).
- **info:** обязательная записываемая структура с точным числом входных и выходных ячеек и декодированных команд. Порядок ячеек: объявления формата, затем R/G/B/A либо столбцы матрицы.

## Результат и время жизни

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует оба выхода; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — отсутствие аргументов, пересечение или некорректность объявлений/потока данных; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — неподдержанные объявления, команды или числовое представление хоста; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — ошибка выделения памяти. При ошибке оба выхода неизменны. Нет объектов VM, callbacks и I/O. Неизменяемый план можно читать одновременно с независимыми рабочими данными и выходами; уничтожать его во время чтения нельзя. Прежний float-конструктор по-прежнему отвергает целые входы.

См. [один отсчёт](FVM_PBJ_NUMBER_PLAN_RUN.ru.md) и [сетку](FVM_PBJ_NUMBER_GRID_RUN.ru.md). Библиотека flashvm, C90/C++98, с v0.2604.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `FVM_PbjFloatInfo` | struct | [include/flashvm/pbj_float.h:29](../include/flashvm/pbj_float.h#L29) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
