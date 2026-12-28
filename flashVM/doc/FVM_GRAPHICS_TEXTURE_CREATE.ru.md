# fvm_graphics_texture_create

[English](FVM_GRAPHICS_TEXTURE_CREATE.md) · [RGBA8 staging](GRAPHICS_TEXTURE.ru.md) · [Example](../examples/embedding/graphics_textures/README.ru.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_create(FVM_GraphicsDevice *device, unsigned int width, unsigned int height, unsigned int faces, unsigned int levels, FVM_GraphicsHandle *out);
```

Выделить обнулённое хранилище RGBA8. width/height — степени двойки 1..2048; faces=1 или 6 (квадратные грани); levels=0 для полной цепочки либо положительная длина начала. out получает токен только при успехе. Исчерпан бюджет/записи: [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46); неверные размеры/аргументы: [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Потерянное устройство: [FVM_ERROR](../include/flashvm/flashvm.h#L45).

device заимствованы; вызывать только в потоке владельца живого устройства. [FVM_OK](../include/flashvm/flashvm.h#L44) означает успех. Срок жизни, пределы и доступность описаны в примере и общем договоре.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:52](../include/flashvm/graphics_texture.h#L52) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
