# PBJ matrix multiplication via C90

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [AS3 tutorial](../../actionscript/swf10_shader_matrix/README.md)

[main.c](main.c) produces a version-1 PBJ program in memory. Its matrix input (1,3,2,4) in column-major order represents rows (1,2), (3,4). The vector (5,6) gives (17,39). No compiled shader is required. From the repository root:

```sh
cc -std=c90 -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_matrix/main.c -lm -o /tmp/pbj-matrix
/tmp/pbj-matrix
```

Expected: `matrix * vector = (17, 39)`. The same plan is used by ShaderJob, interpreter and JIT.
