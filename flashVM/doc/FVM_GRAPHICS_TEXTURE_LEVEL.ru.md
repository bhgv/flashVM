# fvm_graphics_texture_level

[English](FVM_GRAPHICS_TEXTURE_LEVEL.md) · [RGBA8 staging](GRAPHICS_TEXTURE.ru.md) · [Example](../examples/embedding/graphics_textures/README.ru.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_level(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, unsigned int face, unsigned int level, FVM_GraphicsTextureLevel *out);
```

Скопировать ширину, высоту, байтовое смещение и размер грани и уровня от нуля. Установить точный out->struct_size. Неверный индекс/токен/тип/выход: [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), out неизменен. Без callback.

device и handle заимствованы; вызывать только в потоке владельца живого устройства. [FVM_OK](../include/flashvm/flashvm.h#L44) означает успех. Срок жизни, пределы и доступность описаны в примере и общем договоре.

С 0.2822 RGBA16F использует 8 байт на тексель; запросы разметки выдают физический размер, кодировка [FVM_GRAPHICS_TEXTURE_RGBA16F](../include/flashvm/graphics_texture.h#L65). [Договор](GRAPHICS_TEXTURE.ru.md#rgba16f-storage-02822).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:119](../include/flashvm/graphics_texture.h#L119) |
| `FVM_GRAPHICS_TEXTURE_RGBA16F` | enum constant | [include/flashvm/graphics_texture.h:65](../include/flashvm/graphics_texture.h#L65) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureLevel` | struct | [include/flashvm/graphics_texture.h:35](../include/flashvm/graphics_texture.h#L35) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
