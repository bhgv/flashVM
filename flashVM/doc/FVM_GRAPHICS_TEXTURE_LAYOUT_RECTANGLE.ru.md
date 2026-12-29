# fvm_graphics_texture_layout_rectangle

[English](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.md) · [RectangleTexture](AVM2_RECTANGLE_TEXTURE.ru.md)

```c
FVM_Result fvm_graphics_texture_layout_rectangle(unsigned int width,
    unsigned int height, FVM_GraphicsTextureInfo *out);
```

Автономная разметка сторон 1..2048 без ограничения POT. Вызывающий задаёт точный struct_size [FVM_GraphicsTextureInfo](../include/flashvm/graphics_texture.h#L21). [FVM_OK](../include/flashvm/flashvm.h#L44): одна грань, один уровень и width × height × 4 байт; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) не меняет out. Не резервирует память устройства. Без владельца и callback.

[Source / Исходник](../src/capi/graphics_texture_rectangle.c) · [C90 test / Тест](../tests/graphics_rectangle_texture.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_layout_rectangle` | function | [include/flashvm/graphics_texture.h:169](../include/flashvm/graphics_texture.h#L169) |
| `FVM_GraphicsTextureInfo` | struct | [include/flashvm/graphics_texture.h:21](../include/flashvm/graphics_texture.h#L21) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
