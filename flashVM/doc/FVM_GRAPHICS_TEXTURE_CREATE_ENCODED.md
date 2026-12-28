# fvm_graphics_texture_create_encoded

[Русский](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.ru.md)

Native C90 owner-thread API; [header](../include/flashvm/graphics_texture.h).

```c
FVM_Result fvm_graphics_texture_create_encoded(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height, unsigned int faces,
    unsigned int levels, FVM_GraphicsTextureEncoding encoding,
    FVM_GraphicsHandle *out);
```

Dimensions, faces and levels follow [fvm_graphics_texture_create](FVM_GRAPHICS_TEXTURE_CREATE.md). Zero levels selects the whole chain. encoding: RGBA (0), DXT1 (1), DXT5 (2), immutable per token. Layout and budget always use the full RGBA8 chain. DXT1/5 accept matching raw ATF tags (tag 3 permits complete ETC1); ordinary pixel upload and RTT are unsupported. RGBA retains existing uploads. Invalid encoding/arguments return INVALID_ARGUMENT; resource exhaustion/provider failure follow the existing contract. out is unchanged on failure. Release with [fvm_graphics_texture_dispose](FVM_GRAPHICS_TEXTURE_DISPOSE.md).

[ATF](GRAPHICS_ATF.md) · [AGAL](GRAPHICS_AGAL_TEXTURE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:53](../include/flashvm/graphics_texture.h#L53) |
| `fvm_graphics_texture_create_encoded` | function | [include/flashvm/graphics_texture.h:74](../include/flashvm/graphics_texture.h#L74) |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:148](../include/flashvm/graphics_texture.h#L148) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureEncoding` | enum | [include/flashvm/graphics_texture.h:60](../include/flashvm/graphics_texture.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
