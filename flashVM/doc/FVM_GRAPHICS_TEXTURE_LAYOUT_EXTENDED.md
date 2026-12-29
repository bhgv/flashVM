# fvm_graphics_texture_layout_extended

[Русский](FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED.ru.md) · [baselineExtended](AVM2_STAGE3D_EXTENDED.md)

```c
FVM_Result fvm_graphics_texture_layout_extended(unsigned int width,
    unsigned int height, unsigned int levels, int rectangle, FVM_GraphicsTextureInfo *out);
```

Explicit RGBA8 layout up to 4096 per side. POT, one face, levels=0 (full chain) or 1..13; rectangle=1 requires exactly one level and permits NPOT. Validates the output size and arguments before publishing. A full 4096² mip chain is 89,478,484 bytes.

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
