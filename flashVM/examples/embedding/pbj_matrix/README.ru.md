# Умножение матрицы PBJ через C90

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_matrix/README.ru.md)

[main.c](main.c) формирует PBJ версии 1 в памяти. Вход (1,3,2,4) по столбцам представляет строки (1,2), (3,4). Вектор (5,6) даёт (17,39). Скомпилированный шейдер не нужен. Из корня репозитория:

```sh
cc -std=c90 -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_matrix/main.c -lm -o /tmp/pbj-matrix
/tmp/pbj-matrix
```

Ожидается: `matrix * vector = (17, 39)`. Тот же план используют ShaderJob, интерпретатор и JIT.
