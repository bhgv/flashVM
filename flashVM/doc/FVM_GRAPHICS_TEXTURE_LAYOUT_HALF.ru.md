# fvm_graphics_texture_layout_half

[English](FVM_GRAPHICS_TEXTURE_LAYOUT_HALF.md) · [RGBA16F](GRAPHICS_TEXTURE.ru.md#rgba16f-storage-02822) · [Header / Заголовок](../include/flashvm/graphics_texture_half.h)

```c
#include <flashvm/graphics_texture_half.h>
FVM_Result fvm_graphics_texture_layout_half(unsigned int width, unsigned int height,
    unsigned int faces, unsigned int levels, FVM_GraphicsTextureInfo *out);
```

Вычислить плотную разметку RGBA16F без выделения. width/height в пикселях, положительные степени двойки до 2048; faces=1 или 6, куб квадратный; levels=0 полная цепочка или 1..полной. out точный struct_size. 8 байт на тексель, по граням/уровням, без padding, общий предел 256 МиБ. [FVM_OK](../include/flashvm/flashvm.h#L44) выдаёт полную запись, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) сохраняет её. Без устройства, безопасно по потокам, без callback.

С 0.2822, C89, библиотека FlashVM.

```c
FVM_GraphicsTextureInfo info;
info.struct_size = sizeof(info);
status = fvm_graphics_texture_layout_half(2, 2, 6, 0, &info);
/* info.bytes == 240 on success / При успехе info.bytes == 240. */
```

[Executable test / Тест](../tests/graphics_texture_half.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_layout_half` | function | [include/flashvm/graphics_texture_half.h:21](../include/flashvm/graphics_texture_half.h#L21) |
| `FVM_GraphicsTextureInfo` | struct | [include/flashvm/graphics_texture.h:21](../include/flashvm/graphics_texture.h#L21) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
