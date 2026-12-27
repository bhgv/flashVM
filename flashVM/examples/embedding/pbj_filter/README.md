# C ShaderFilter extent geometry

[Русский](README.ru.md) · [C API](../../../doc/PBJ_FILTER_BOUNDS.md) · [AS3 tutorial](../../actionscript/swf10_shader_filter/README.md)

[main.c](main.c) computes the extended rectangle of a 100 × 80 bitmap. From the repository root:

```sh
cc -std=c90 -IflashVM/include flashVM/src/capi/pbj_filter.c \
  flashVM/examples/embedding/pbj_filter/main.c -o /tmp/pbj-filter
/tmp/pbj-filter
```

Expected lines: `-5 -6 112 94` and `2 0 0 1 8 5` (source window, destination origin, size). No renderer, Flash or Dis context is required.

The third line, `-4.5 -5.5 22 22 | 3 5 0 0 8 6`, describes the full extended sampling grid and clipped destination. Read [fvm_pbj_filter_extended_grid](../../../doc/FVM_PBJ_FILTER_EXTENDED_GRID.md) for ownership, signed extensions, empty geometry and failure contracts.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../../../include/flashvm/pbj_filter.h#L95) |
<!-- source-links:end -->
