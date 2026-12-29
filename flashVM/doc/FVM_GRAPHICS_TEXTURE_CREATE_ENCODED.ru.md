# fvm_graphics_texture_create_encoded

[English](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.md)

Нативный API C90, поток владельца; [заголовок](../include/flashvm/graphics_texture.h).

```c
FVM_Result fvm_graphics_texture_create_encoded(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int faces,
    unsigned int levels, FVM_GraphicsTextureEncoding encoding,
    FVM_GraphicsHandle *out);
```

Размеры, грани и уровни как у [fvm_graphics_texture_create](FVM_GRAPHICS_TEXTURE_CREATE.ru.md). Ноль levels выбирает всю цепочку. encoding: RGBA (0), DXT1 (1), DXT5 (2); неизменное свойство токена. Размер и бюджет RGBA/DXT1/DXT5 — полная RGBA8-цепочка. DXT1/5 загружаются соответствующим тегом raw ATF (3 допускает полный ETC1), обычная загрузка пикселей и RTT запрещены. RGBA допускает существующие способы загрузки. Неверный формат/аргумент — INVALID_ARGUMENT; нехватка памяти/слотов и ошибки провайдера передаются существующим путём. out не меняется при отказе. Освобождение — [fvm_graphics_texture_dispose](FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md).

[ATF](GRAPHICS_ATF.ru.md) · [AGAL](GRAPHICS_AGAL_TEXTURE.ru.md).

С 0.2822 [FVM_GRAPHICS_TEXTURE_RGBA16F](../include/flashvm/graphics_texture.h#L65) (3) — отдельное нативное хранилище, не код AGAL. Встроенный CPU без constrained; 8 байт на тексель, тот же бюджет и правила POT/mip. [Разметка](FVM_GRAPHICS_TEXTURE_LAYOUT_HALF.ru.md), [загрузка](FVM_GRAPHICS_TEXTURE_UPLOAD_HALF.ru.md) и [чтение](FVM_GRAPHICS_TEXTURE_READ_HALF.ru.md). Другой провайдер/constrained — [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). ATF и обычный upload/read не допускаются. Выбор грани — [RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826); [нативный MRT](GRAPHICS_AGAL2.ru.md#rgba16f-mrt-02823) с 0.2823.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:53](../include/flashvm/graphics_texture.h#L53) |
| `fvm_graphics_texture_create_encoded` | function | [include/flashvm/graphics_texture.h:77](../include/flashvm/graphics_texture.h#L77) |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:151](../include/flashvm/graphics_texture.h#L151) |
| `FVM_GRAPHICS_TEXTURE_RGBA16F` | enum constant | [include/flashvm/graphics_texture.h:65](../include/flashvm/graphics_texture.h#L65) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureEncoding` | enum | [include/flashvm/graphics_texture.h:60](../include/flashvm/graphics_texture.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
