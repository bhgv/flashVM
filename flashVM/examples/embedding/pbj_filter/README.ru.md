# Геометрия расширений ShaderFilter на C

[English](README.md) · [C API](../../../doc/PBJ_FILTER_BOUNDS.ru.md) · [Туториал AS3](../../actionscript/swf10_shader_filter/README.ru.md)

[main.c](main.c) вычисляет расширенный прямоугольник растра 100 × 80. Из корня репозитория:

```sh
cc -std=c90 -IflashVM/include flashVM/src/capi/pbj_filter.c \
  flashVM/examples/embedding/pbj_filter/main.c -o /tmp/pbj-filter
/tmp/pbj-filter
```

Ожидаются строки `-5 -6 112 94` и `2 0 0 1 8 5` (окно источника, начало назначения, размеры). Рендерер и контексты Flash/Dis не нужны.

Третья строка, `-4.5 -5.5 22 22 | 3 5 0 0 8 6`, описывает полную расширенную сетку выборки и обрезанное назначение. См. [fvm_pbj_filter_extended_grid](../../../doc/FVM_PBJ_FILTER_EXTENDED_GRID.ru.md) о владении, знаковых расширениях, пустой геометрии и ошибках.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../../../include/flashvm/pbj_filter.h#L95) |
<!-- source-links:end -->
