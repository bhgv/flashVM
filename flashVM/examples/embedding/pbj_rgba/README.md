# Convert a PBJ grid to RGBA8

[Русский](README.ru.md)

1. Read [fvm_pbj_float_rgba8](../../../doc/FVM_PBJ_FLOAT_RGBA8.md).
2. Build the FlashVM embedding examples and target `flashvm_examples_embedding_pbj_rgba_main`.
3. Run the target. It prints two RGBA pixels: `255 0 255 255` and `128 255 0 255`.
4. Explore [main.c](main.c), changing each normalized channel and transparency mode. This helper needs neither a VM nor an OS-specific graphics backend.

See the [C grid tutorial](../pbj_grid/README.md) to produce the float values instead of using constants.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:26](../../../include/flashvm/pbj_rgba.h#L26) |
<!-- source-links:end -->
