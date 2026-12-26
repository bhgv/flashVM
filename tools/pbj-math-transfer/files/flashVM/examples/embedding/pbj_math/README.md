# Finite PBJ math via the C90 plan

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [AS3 tutorial](../../actionscript/swf10_shader_math/README.md)

[main.c](main.c) builds a tiny version-1 PBJ program in memory, computes a square root and checks that a negative input returns FVM_ERROR without changing output. From the repository root:

```sh
cc -std=c90 -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/examples/embedding/pbj_math/main.c -lm -o /tmp/pbj-math
/tmp/pbj-math
```

Expected: `sqrt(9) = 3`, then `invalid domain preserves 3`. The same C implementation runs in interpreter/JIT ShaderJob and ShaderFilter.
