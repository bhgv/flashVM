# Геометрия расширений ShaderFilter на C

[English](README.md) · [C API](../../../doc/PBJ_FILTER_BOUNDS.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_filter/README.ru.md)

[main.c](main.c) вычисляет расширенный прямоугольник растра 100 × 80. Из корня репозитория:

```sh
cc -std=c90 -IflashVM/include flashVM/src/capi/pbj_filter.c \
  flashVM/examples/embedding/pbj_filter/main.c -o /tmp/pbj-filter
/tmp/pbj-filter
```

Ожидаются строки `-5 -6 112 94` и `2 0 0 1 8 5` (окно источника, начало назначения, размеры). Рендерер и контексты Flash/Dis не нужны.
