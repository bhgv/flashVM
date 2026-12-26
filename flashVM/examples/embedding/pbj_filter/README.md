# C ShaderFilter extent geometry

[Русский](README.ru.md) · [C API](../../../doc/PBJ_FILTER_BOUNDS.md) · [AS3 tutorial](../../actionscript/swf10_shader_filter/README.md)

[main.c](main.c) computes the extended rectangle of a 100 × 80 bitmap. From the repository root:

```sh
cc -std=c90 -IflashVM/include flashVM/src/capi/pbj_filter.c \
  flashVM/examples/embedding/pbj_filter/main.c -o /tmp/pbj-filter
/tmp/pbj-filter
```

Expected lines: `-5 -6 112 94` and `2 0 0 1 8 5` (source window, destination origin, size). No renderer, Flash or Dis context is required.
