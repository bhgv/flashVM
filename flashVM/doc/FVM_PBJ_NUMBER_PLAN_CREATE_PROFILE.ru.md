# fvm_pbj_number_plan_create_profile

[English](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md) · [Руководство](PBJ_NUMBER_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_player10/README.ru.md)

Заголовок: [flashvm/pbj_number_plan.h](../include/flashvm/pbj_number_plan.h). Библиотека: flashvm; C90/C++98, с v0.2613.

Создаёт неизменяемый числовой план с независимыми банками и явными флагами совместимости. [Исходник](../src/capi/pbj_float_plan.c).

## Синтаксис и параметры

```c
FVM_Result fvm_pbj_number_plan_create_profile(const FVM_Pbj *source,
    unsigned int flags, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info);
```

- **source:** живой заимствованный [каталог PBJ](FVM_PBJ_OPEN.ru.md). План не заимствует его данные.
- **flags:** ноль выбирает строгий числовой режим; [`FVM_PBJ_NUMBER_SAMPLED`](../include/flashvm/pbj_number_plan.h#L128) допускает поддержанную выборку текстур; [`FVM_PBJ_NUMBER_ZERO_OUTPUT`](../include/flashvm/pbj_number_plan.h#L129) инициализирует последний выбранный выход нулём binary32 в начале каждого отсчёта. Флаги объединяются побитовым ИЛИ. Другие биты недопустимы.
- **out, info:** обязательные записываемые адреса для владеющего плана и точных количеств ячеек и операций.

## Результаты и время жизни

[`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует оба результата. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) (включая неизвестные флаги, недопустимые объявления и чтение неинициализированных ячеек), [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) и [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) оставляют оба результата прежними. Освобождать через [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md). Неизменяемый план могут совместно читать независимые потоки; время жизни должно покрывать все обращения.

ZERO_OUTPUT инициализирует лишь объявленные каналы выбранного выхода; прежние выходы и произвольные временные регистры всё ещё требуют присваивания перед чтением. Старый [конструктор](FVM_PBJ_NUMBER_PLAN_CREATE.ru.md) остаётся строгим. На границе AS3 ShaderJob и ShaderFilter выбирают оба флага. Исполнение: [fvm_pbj_number_plan_run](FVM_PBJ_NUMBER_PLAN_RUN.ru.md) или [fvm_pbj_number_grid_run_range](FVM_PBJ_NUMBER_GRID_RUN_RANGE.ru.md). Новое представление чисел и GPU не вводятся.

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
| `fvm_pbj_number_grid_run_range` | function | [include/flashvm/pbj_number_plan.h:68](../include/flashvm/pbj_number_plan.h#L68) |
| `fvm_pbj_number_plan_create_profile` | function | [include/flashvm/pbj_number_plan.h:143](../include/flashvm/pbj_number_plan.h#L143) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../include/flashvm/pbj_number_plan.h#L37) |
| `FVM_PBJ_NUMBER_SAMPLED` | macro / define | [include/flashvm/pbj_number_plan.h:128](../include/flashvm/pbj_number_plan.h#L128) |
| `FVM_PBJ_NUMBER_ZERO_OUTPUT` | macro / define | [include/flashvm/pbj_number_plan.h:129](../include/flashvm/pbj_number_plan.h#L129) |
| `FVM_PbjFloatInfo` | struct | [include/flashvm/pbj_float.h:29](../include/flashvm/pbj_float.h#L29) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
