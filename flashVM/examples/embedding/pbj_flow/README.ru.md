# Структурные условия PBJ на C90

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_flow/README.ru.md)

Нативный хост создаёт ограниченную условную программу PBJ без поддержки AVM и GPU. [Пример](main.c) объявляет float3-вход (условие, значение при истине, значение при лжи), float1-выход и прямой блок IF/ELSE. Поток намеренно содержит ненулевое заполнение исторически неиспользуемых позиций IF, ELSE, ENDIF и обычной MOV. Эти байты не могут менять условие, назначение или выбор. Обе ветви записывают выход, поэтому компилятор плана может доказать его инициализацию на каждом пути.

## Сборка и запуск из корня репозитория

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_flow/main.c -lm -o /tmp/pbj-flow
/tmp/pbj-flow
```

Ожидаемый результат:

```text
false: 9
true: 7
```

1. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.ru.md) копирует каталог записей.
2. [fvm_pbj_float_plan_create](../../../doc/FVM_PBJ_FLOAT_PLAN_CREATE.ru.md) проверяет вложенность и условие, вычисляет прямые цели переходов. IF сохраняет обе маски инициализации; ELSE восстанавливает входное состояние, ENDIF пересекает входящие пути.
3. [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.ru.md) освобождает исходные байты. Неизменяемый план владеет декодированными операциями.
4. [fvm_pbj_float_plan_run](../../../doc/FVM_PBJ_FLOAT_PLAN_RUN.ru.md) исполняет только одну ветвь. Пример повторно использует план с условиями 0 и 2, получая 9 и 7 соответственно. При ошибке исполняемой ветви выход не меняется.
5. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md) освобождает память плана после завершения читателей.

Вложенные IF и скалярный SELECT обоих банков проверяют отдельные [регрессии](../../../tests/pbj_flow.c). Та же нативная реализация обслуживает ShaderJob в интерпретаторе и JIT.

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
