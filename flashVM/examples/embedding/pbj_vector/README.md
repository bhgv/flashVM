# PBJ vector reduction via C90

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [AS3 tutorial](../../actionscript/swf10_shader_vector_math/README.md)

[main.c](main.c) produces a version-1 PBJ program in memory with different input and output arities, computes the length of (3,4). From the repository root:

```sh
cc -std=c90 -IflashVM/include \
  flashVM/src/capi/pbj.c flashVM/src/capi/pbj_scan.c \
  flashVM/src/capi/pbj_binary32.c flashVM/src/capi/pbj_float_decode.c \
  flashVM/src/capi/pbj_float_plan.c flashVM/src/capi/pbj_float_eval.c \
  flashVM/src/capi/pbj_float_flow.c flashVM/src/capi/pbj_float_typed.c \
  flashVM/examples/embedding/pbj_vector/main.c -lm -o /tmp/pbj-vector
/tmp/pbj-vector
```

Expected: `length(3,4) = 5`. The C plan is shared by the VM and independent hosts.
