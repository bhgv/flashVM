# RGBA8 texture staging storage

[Русский](GRAPHICS_TEXTURE.ru.md) · [Device ABI](GRAPHICS_DEVICE.md) · [Example](../examples/embedding/graphics_textures/README.md)

[RectangleTexture (NPOT)](AVM2_RECTANGLE_TEXTURE.md) · [Layout](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.md).

R14 adds real, zero-filled packed texture storage over the existing generic
provider buffer ABI. It owns one native storage entry per texture, so bytes
and slot limits are shared with geometry buffers and the back/front pair.
This is a portable staging resource for Stage3D texture binding and
GPU upload, not a sampleable image on a graphics card. No provider ABI revision
or GL/Vulkan dependency is required.

The base side range is 1..2048, powers of two. 2D uses one face (rectangular
images are allowed); cube uses six square faces. A zero requested level count
selects the full mip chain to 1x1; a positive count selects its prefix.
Bytes are R,G,B,A in that order, one byte each, tightly packed with no row
padding, face-major then mip-major. A rectangular mip halves both sides,
clamped separately to one. Cube face numbers are 0..5; the guest adapter
uses these numbers. No implicit mip generation, format or alpha conversion,
or automatic ATF decompression. Explicit [ATF upload](GRAPHICS_ATF.md) expands BC1/BC3.

The owner calls create, info/level, upload, dispose. Passing a texture token
to an ordinary buffer info/upload/dispose or legacy upload batch is invalid;
texture APIs also reject ordinary, foreign, disposed and lost tokens.
Device loss/destruction releases every texture as well as geometry.

- [fvm_graphics_texture_layout](FVM_GRAPHICS_TEXTURE_LAYOUT.md)
- [fvm_graphics_texture_create](FVM_GRAPHICS_TEXTURE_CREATE.md)
- [fvm_graphics_texture_create_encoded](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.md)
- [fvm_graphics_texture_encoding](FVM_GRAPHICS_TEXTURE_ENCODING.md)
- [fvm_graphics_texture_info](FVM_GRAPHICS_TEXTURE_INFO.md)
- [fvm_graphics_texture_level](FVM_GRAPHICS_TEXTURE_LEVEL.md)
- [fvm_graphics_texture_upload](FVM_GRAPHICS_TEXTURE_UPLOAD.md)
- [fvm_graphics_texture_dispose](FVM_GRAPHICS_TEXTURE_DISPOSE.md)

The independent C90 [test](../tests/graphics_texture_fixture.inc) checks a
4x2 rectangular chain, all six 2x2 cube faces, exact bytes and rollback,
shared budget, stale and cross-device tokens, batch type rejection, and an
injected failure through an independent mock. [AS3 textures](AVM2_STAGE3D_TEXTURES.md) use this storage.
[Native reference sampling](GRAPHICS_SAMPLER.md) now supports normalized RGBA8, filtering, explicit mip LOD and cube selection. [AGAL tex](GRAPHICS_AGAL_TEXTURE.md) uses it on CPU. Physical compressed and GPU textures remain open.

[Read one mip](FVM_GRAPHICS_TEXTURE_READ.md) and [render into a mip](GRAPHICS_RENDER_TEXTURE.md).

Logical DXT1/DXT5 is immutable, uses the same RGBA8 budget, allows matching ATF and reads but not ordinary upload/RTT. GPU compressed storage remains open.

**0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.md) — explicit opt-in, RGBA8 2D/NPOT up to 4096 and 13 mips; no cube/ATF or GPU expansion.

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
| `fvm_graphics_texture_encoding` | function | [include/flashvm/graphics_texture.h:100](../include/flashvm/graphics_texture.h#L100) |
| `fvm_graphics_texture_info` | function | [include/flashvm/graphics_texture.h:108](../include/flashvm/graphics_texture.h#L108) |
| `fvm_graphics_texture_layout` | function | [include/flashvm/graphics_texture.h:156](../include/flashvm/graphics_texture.h#L156) |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:116](../include/flashvm/graphics_texture.h#L116) |
| `fvm_graphics_texture_upload` | function | [include/flashvm/graphics_texture.h:130](../include/flashvm/graphics_texture.h#L130) |
<!-- source-links:end -->
