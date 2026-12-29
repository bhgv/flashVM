# fvm_graphics_texture_layout_extended

[English](FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED.md) · [baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md)

```c
FVM_Result fvm_graphics_texture_layout_extended(unsigned int width,
    unsigned int height, unsigned int levels, int rectangle, FVM_GraphicsTextureInfo *out);
```

Явная разметка RGBA8 до 4096 на сторону: POT, одна грань и 0 (вся цепочка) либо 1..13 уровней; rectangle=1 требует ровно один уровень, допускает NPOT. Проверяет размер структуры и параметры до записи. 4096² с полной цепочкой = 89 478 484 байта.

[Source / Исходник](../src/capi/graphics_texture.c) · [Test / Тест](../tests/graphics_texture_extended.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_layout_extended` | function | [include/flashvm/graphics_texture.h:88](../include/flashvm/graphics_texture.h#L88) |
| `FVM_GraphicsTextureInfo` | struct | [include/flashvm/graphics_texture.h:21](../include/flashvm/graphics_texture.h#L21) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
