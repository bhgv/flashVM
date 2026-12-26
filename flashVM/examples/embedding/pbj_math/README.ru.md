# Конечная математика PBJ через план C90

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_math/README.ru.md)

[main.c](main.c) формирует в памяти маленькую программу PBJ версии 1, вычисляет квадратный корень и проверяет, что отрицательный вход возвращает [FVM_ERROR](../../../include/flashvm/flashvm.h#L45) без изменения выхода. Из корня репозитория:

```sh
cc -std=c90 -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_math/main.c -lm -o /tmp/pbj-math
/tmp/pbj-math
```

Ожидается: `sqrt(9) = 3`, затем `invalid domain preserves 3`. Та же реализация C используется в ShaderJob и ShaderFilter интерпретатора/JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../../../include/flashvm/flashvm.h#L45) |
<!-- source-links:end -->
