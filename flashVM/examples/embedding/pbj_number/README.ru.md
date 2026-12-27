# Точные числовые параметры PBJ на C90

[English](README.md) · [Руководство](../../../doc/PBJ_NUMBER_PLAN.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_number/README.ru.md)

[Пример](main.c) передаёт 16777217 в целый регистр. Float не представляет это число точно. Сравнение с целой константой выполняется до преобразования результата во float. Канонический bool результата (0/1) преобразуется командой B2I в int, затем I2F во float: ожидается единица.

## Сборка и запуск из корня репозитория

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj*.c \
  flashVM/examples/embedding/pbj_number/main.c -lm -o /tmp/pbj-number
/tmp/pbj-number
```

Ожидаемый вывод: `input 16777217: exact equality = 1`.

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.ru.md) копирует и проверяет программу.
2. [fvm_pbj_number_plan_create](../../../doc/FVM_PBJ_NUMBER_PLAN_CREATE.ru.md) разрешает числовые входы. После успеха можно закрыть исходную программу.
3. [fvm_pbj_number_plan_run](../../../doc/FVM_PBJ_NUMBER_PLAN_RUN.ru.md) принимает double в порядке объявлений и каналов. Целые signed32 и сырой bool сохраняются точно, float округляется в binary32.
4. [fvm_pbj_number_grid_run](../../../doc/FVM_PBJ_NUMBER_GRID_RUN.ru.md) обходит сетку со снимком входов и опросом бюджета. Координаты заменяют только float-ячейки.
5. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md) освобождает тот же план.

[Регрессия](../../../tests/pbj_number.c) проверяет диапазоны, разные банки, координаты, отмену и отказ старого float API от целых входов.

Функция `reductions()` передаёт bool4 `[1, 0, 1, 0]` через тот же числовой план. ANY/ALL дают `1 0` в двух выходных каналах. Затем последняя ячейка обратного swizzle становится 2: вычисление отказывает, прежние два результата сохраняются. Ожидается `reduction any/all = 1 0; atomic = 1`.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../../../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../../../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../../../include/flashvm/pbj_number_plan.h#L37) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
<!-- source-links:end -->
