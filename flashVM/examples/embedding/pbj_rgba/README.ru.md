# Преобразовать сетку PBJ в RGBA8

[English](README.md)

1. Изучите [fvm_pbj_float_rgba8](../../../doc/FVM_PBJ_FLOAT_RGBA8.ru.md).
2. Соберите примеры встраивания FlashVM и цель `flashvm_examples_embedding_pbj_rgba_main`.
3. Запустите цель. Она выведет два пикселя RGBA: `255 0 255 255` и `128 255 0 255`.
4. Изучите [main.c](main.c), измените нормированные каналы и режим прозрачности. Помощник не требует VM или графического бэкенда ОС.

См. [учебник C-сетки](../pbj_grid/README.ru.md), чтобы получать float-значения вычислением, а не константами.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:26](../../../include/flashvm/pbj_rgba.h#L26) |
<!-- source-links:end -->
