# fvm_graphics_texture_layout_half

[Русский](FVM_GRAPHICS_TEXTURE_LAYOUT_HALF.ru.md) · [RGBA16F](GRAPHICS_TEXTURE.md#rgba16f-storage-02822) · [Header / Заголовок](../include/flashvm/graphics_texture_half.h)

```c
#include <flashvm/graphics_texture_half.h>
FVM_Result fvm_graphics_texture_layout_half(unsigned int width, unsigned int height,
    unsigned int faces, unsigned int levels, FVM_GraphicsTextureInfo *out);
```

Compute the full packed RGBA16F layout without allocation. width/height in pixels, positive powers of two up to 2048; faces=1 or 6, cube square; levels=0 full chain or 1..full. out exact struct_size. Eight bytes per texel, face-major/mip-major, no padding, global 256 MiB cap. [FVM_OK](../include/flashvm/flashvm.h#L44) writes the complete descriptor; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) otherwise preserves it. Device-independent, thread-safe, no callbacks.

Since 0.2822, C89, linked FlashVM library.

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
