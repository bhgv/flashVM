# fvm_graphics_texture_read_half

[English](FVM_GRAPHICS_TEXTURE_READ_HALF.md) · [RGBA16F](GRAPHICS_TEXTURE.ru.md#rgba16f-storage-02822) · [Header / Заголовок](../include/flashvm/graphics_texture_half.h)

```c
#include <flashvm/graphics_texture_half.h>
FVM_Result fvm_graphics_texture_read_half(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, unsigned int level, void *rgba16f, size_t bytes);
```

Копировать целую сырую half-грань/mip в доступный для записи rgba16f. Живой RGBA16F-токен своего устройства, face/level от нуля, bytes ровно width*height*8. Без выделения, преобразования или нормировки. [FVM_OK](../include/flashvm/flashvm.h#L44) копирует точные слова; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном типе/диапазоне/размере или null; при отказе выход неизменен. Синхронно в потоке владельца, без удержания памяти.

С 0.2822, C89, библиотека FlashVM.

```c
unsigned char pixel[8];
/* Live 1x1 RGBA16F / Живая 1x1. */
status = fvm_graphics_texture_read_half(device, texture, 0, 0, pixel, sizeof(pixel));
```

[Executable test / Тест](../tests/graphics_texture_half.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_read_half` | function | [include/flashvm/graphics_texture_half.h:48](../include/flashvm/graphics_texture_half.h#L48) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
