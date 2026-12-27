# Native texture storage R14

[Русский](GRAPHICS_TEXTURE.ru.md) · [API](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_textures/README.md)

The native C ABI stores packed 2D or cube RGBA8 data in the common graphics-device token table. The CPU and independent mock use the unchanged provider ABI; no GL objects. Each face retains its allocated mip levels starting at zero; dimensions are floor-halved and clamped to one. The total storage size includes every face and level and is calculated before allocation. Textures reject typed geometry queries, while trusted native code may still use the common raw byte storage. Device info resource count includes textures.

Face-major layout: all mips of face 0, then those of face 1, etc. Numeric faces are not yet mapped to cube sampler directions. Straight-alpha RGBA8, top row first; source stride can include padding, removed before a single atomic upload. The device owns the packed snapshot. Dimensions, overflow, tokens and lengths are checked before callbacks. Dispose, loss and device destruction release the entire chain.

## API

- [`fvm_graphics_texture_create`](FVM_GRAPHICS_TEXTURE_CREATE.md)
- [`fvm_graphics_texture_info`](FVM_GRAPHICS_TEXTURE_INFO.md)
- [`fvm_graphics_texture_level`](FVM_GRAPHICS_TEXTURE_LEVEL.md)
- [`fvm_graphics_texture_upload_level`](FVM_GRAPHICS_TEXTURE_UPLOAD_LEVEL.md)
- [`fvm_graphics_texture_dispose`](FVM_GRAPHICS_TEXTURE_DISPOSE.md)

## Boundaries

Storage and upload, not GPU texture objects or sampling. Automatic mip generation, AS3 TextureBase/Texture/CubeTexture, BitmapData/BGRA conversion, ATF compression, AGAL, drawing and physical providers remain open. NPOT storage is permitted in the native API; historical profile rules will be applied by the guest API.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:63](../include/flashvm/graphics_texture.h#L63) |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:102](../include/flashvm/graphics_texture.h#L102) |
| `fvm_graphics_texture_info` | function | [include/flashvm/graphics_texture.h:72](../include/flashvm/graphics_texture.h#L72) |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:80](../include/flashvm/graphics_texture.h#L80) |
| `fvm_graphics_texture_upload_level` | function | [include/flashvm/graphics_texture.h:93](../include/flashvm/graphics_texture.h#L93) |
<!-- source-links:end -->
