# Типизированные регистры плана Pixel Bender на C90

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_typed/README.ru.md)

Пример вычисляет небольшую программу PBJ из исходников в нативном хосте без AVM и дисплея. Один публичный float-вход преобразуется в целое, сравнивается с загруженной целой константой (3) и возвращается как float-булево. Бит банка регистра (0x8000) различает целочисленные временные и float-регистры.

## Сборка и запуск

Из корня репозитория, с компилятором C90 и математической библиотекой C:

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_typed/main.c -lm -o /tmp/pbj-typed
/tmp/pbj-typed
```

Ожидаемый выход: `round(1.5) < 3 = 1`.

## Порядок вызовов

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.ru.md) владеет неизменяемой копией записей исходника.
2. [fvm_pbj_float_plan_create](../../../doc/FVM_PBJ_FLOAT_PLAN_CREATE.ru.md) проверяет оба банка регистров и создаёт повторно используемый план. Исходник сразу освобождается вызовом [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.ru.md).
3. [fvm_pbj_float_plan_run](../../../doc/FVM_PBJ_FLOAT_PLAN_RUN.ru.md) вычисляет единственный вход: FLOAT_INT округляет 1.5 до 2, LOAD записывает 3 в другой int-регистр, LESS записывает 1 в i0.r, INT_FLOAT публикует конечный float. Неверный банк, арность или неинициализированное чтение отвергаются до исполнения; переполнение преобразования оставляет выход неизменным.
4. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md) освобождает план после завершения читателей, в том числе при ошибке.

Тот же исполнитель C90 обслуживает ShaderJob в интерпретаторе и JIT. Графика и GPU не нужны; публичный ABI по-прежнему состоит из float-ячеек.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../../../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_float_plan_run` | function | [include/flashvm/pbj_float.h:57](../../../include/flashvm/pbj_float.h#L57) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
<!-- source-links:end -->
