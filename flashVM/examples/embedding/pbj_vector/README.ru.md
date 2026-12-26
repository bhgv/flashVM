# Векторная редукция PBJ посредством C90

[English](README.md) · [API плана](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_vector_math/README.ru.md)

[main.c](main.c) формирует в памяти PBJ версии 1 с разными арностями входа и выхода, вычисляет длину (3,4). Из корня репозитория:

```sh
cc -std=c90 -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_vector/main.c -lm -o /tmp/pbj-vector
/tmp/pbj-vector
```

Ожидается: `length(3,4) = 5`. План C используется совместно VM и независимыми хостами.
