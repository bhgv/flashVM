# Исторический частичный результат PBJ на C90

[English](README.md) · [Числовой план](../../../doc/PBJ_NUMBER_PLAN.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_control/README.ru.md)

[main.c](main.c) описывает результат float4, в который записаны только зелёный и альфа. Строгий конструктор C отвергает незаписанные каналы; явный исторический профиль инициализирует их. Бинарный входной файл не нужен.

## Сборка и запуск из корня репозитория

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj*.c flashVM/examples/embedding/pbj_player10/main.c \
  -lm -o /tmp/pbj-player10
/tmp/pbj-player10
```

Ожидаемый вывод: `RGBA = 0 0.5 0 1`.

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.ru.md) копирует и проверяет записи формата.
2. [fvm_pbj_validate_control_banks](../../../doc/FVM_PBJ_VALIDATE_CONTROL_BANKS.ru.md) отдельно проверяет узкие условия банков IF/SELECT.
3. [fvm_pbj_number_plan_create_profile](../../../doc/FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.ru.md) компилирует с ZERO_OUTPUT. Затем программу можно [закрыть](../../../doc/FVM_PBJ_CLOSE.ru.md).
4. [fvm_pbj_number_plan_run](../../../doc/FVM_PBJ_NUMBER_PLAN_RUN.ru.md) при успехе записывает все четыре ячейки. Каждый отсчёт начинается с обнуления выбранного выхода независимо от прежних значений назначения.
5. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md) освобождает владеющий план.

[Нативная регрессия](../../../tests/pbj_player10.c) также проверяет строгий режим, повторные отсчёты, неизвестные флаги, временные регистры и все комбинации банков SELECT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_plan_create_profile` | function | [include/flashvm/pbj_number_plan.h:143](../../../include/flashvm/pbj_number_plan.h#L143) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../../../include/flashvm/pbj_number_plan.h#L37) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
| `fvm_pbj_validate_control_banks` | function | [include/flashvm/pbj.h:161](../../../include/flashvm/pbj.h#L161) |
<!-- source-links:end -->
