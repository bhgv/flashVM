# fvm_graphics_texture_dispose

[English](FVM_GRAPHICS_TEXTURE_DISPOSE.md) · [RGBA8 staging](GRAPHICS_TEXTURE.ru.md) · [Example](../examples/embedding/graphics_textures/README.ru.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);
```

Синхронно освободить живое хранилище и погасить токен. Чужой, обычный буфер, устаревший или потерянный handle: [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Не возвращает гостевой указатель или данные; повтор — недопустимый токен.

device и handle заимствованы; вызывать только в потоке владельца живого устройства. [FVM_OK](../include/flashvm/flashvm.h#L44) означает успех. Срок жизни, пределы и доступность описаны в примере и общем договоре.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:151](../include/flashvm/graphics_texture.h#L151) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
