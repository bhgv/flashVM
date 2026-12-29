# fvm_graphics_texture_encoding

[English](FVM_GRAPHICS_TEXTURE_ENCODING.md)

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_encoding(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsTextureEncoding *out);
```

Поток владельца. Записывает логическую кодировку живой текстуры своего устройства в out. RGBA=0, DXT1=1, DXT5=2; фактическое хранилище RGBA/DXT1/DXT5 — RGBA8. Чужой/устаревший/нетекстурный токен, null out или потерянное устройство: INVALID_ARGUMENT, out неизменен. Нет выделения, callback или передачи владения. См. [fvm_graphics_texture_create_encoded](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.ru.md).

С 0.2822 RGBA16F использует 8 байт на тексель; запросы разметки выдают физический размер, кодировка [FVM_GRAPHICS_TEXTURE_RGBA16F](../include/flashvm/graphics_texture.h#L65). [Договор](GRAPHICS_TEXTURE.ru.md#rgba16f-storage-02822).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create_encoded` | function | [include/flashvm/graphics_texture.h:77](../include/flashvm/graphics_texture.h#L77) |
| `fvm_graphics_texture_encoding` | function | [include/flashvm/graphics_texture.h:103](../include/flashvm/graphics_texture.h#L103) |
| `FVM_GRAPHICS_TEXTURE_RGBA16F` | enum constant | [include/flashvm/graphics_texture.h:65](../include/flashvm/graphics_texture.h#L65) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureEncoding` | enum | [include/flashvm/graphics_texture.h:60](../include/flashvm/graphics_texture.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
