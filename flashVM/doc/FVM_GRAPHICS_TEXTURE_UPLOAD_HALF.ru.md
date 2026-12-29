# fvm_graphics_texture_upload_half

[English](FVM_GRAPHICS_TEXTURE_UPLOAD_HALF.md) · [RGBA16F](GRAPHICS_TEXTURE.ru.md#rgba16f-storage-02822) · [Header / Заголовок](../include/flashvm/graphics_texture_half.h)

```c
#include <flashvm/graphics_texture_half.h>
FVM_Result fvm_graphics_texture_upload_half(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, unsigned int level, const void *rgba16f, size_t bytes);
```

Заменить целую грань/mip. Живой нативный RGBA16F-токен своего устройства; face/level от нуля; rgba16f ненулевые заимствованные байты little-endian RGBA binary16; bytes ровно width*height*8. Все компоненты конечны (включая знаковые нули/субнормальные). Без частичной записи и преобразования; успешная копия обновляет резидентность. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном диапазоне/размере/токене или NaN/Inf, отказ провайдера передаётся. Данные при отказе целы. Синхронно в потоке владельца, без повторного входа и удержания источника.

С 0.2822, C89, библиотека FlashVM.

```c
const unsigned char pixel[8] = {0, 0x40, 0, 0xbc, 0, 0, 0, 0x3c};
/* (2,-1,0,1), live 1x1 RGBA16F / Живая 1x1. */
status = fvm_graphics_texture_upload_half(device, texture, 0, 0, pixel, sizeof(pixel));
```

[Executable test / Тест](../tests/graphics_texture_half.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_upload_half` | function | [include/flashvm/graphics_texture_half.h:37](../include/flashvm/graphics_texture_half.h#L37) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
