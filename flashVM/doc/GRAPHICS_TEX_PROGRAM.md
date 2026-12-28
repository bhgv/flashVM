# AGAL1 2D sampling and texture slots (R16)

[Русский](GRAPHICS_TEX_PROGRAM.ru.md) · [AGAL plans](GRAPHICS_PROGRAM.md) · [Storage](GRAPHICS_TEXTURE.md)

The [published sampler state](GRAPHICS_SAMPLER.md) is reused unchanged; the AGAL path requests mip-none and lod=0.

A texture is owned by a GraphicsDevice, not by a shader. The device holds eight
weak native tokens for the fragment registers fs0 through fs7. The managed
Context3D keeps strong GC edges to the selected TextureBase wrappers. A
forgotten selected texture therefore survives collection. Explicit disposal
clears all slots selecting that texture; replacing or unbinding a slot never
disposes its previous resource. Context retirement destroys the device and
detaches all managed edges. No managed pointers enter the provider.

## Supported instructions

`tex oc, v0, fs7 <2d, clamp, nearest, nomip>` reads XY after source swizzle
and writes selected RGBA lanes. The existing decoder checks lane initialization
and vertex-to-fragment varying linkage. The sampler has a distinct eight-byte
wire operand: a 16-bit index, zero bias/reserved byte, register type 5 and
mode fields. RGBA 2D, mip level 0, clamp/repeat (both axes), and cube mip 0 clamp
with nearest/linear are accepted. Cube uses XYZ swizzle and the
[reference cube sampler](FVM_GRAPHICS_TEXTURE_SAMPLE_CUBE.md). See the [AGAL bytecode format](https://airsdk.dev/docs/development/appendixes/adobe-graphics-assembly-language-agal/agal-bytecode-format).
The CPU executor uses [fvm_graphics_texture_sample_face](FVM_GRAPHICS_TEXTURE_SAMPLE_FACE.md),
with normalized coordinates increasing down/right and straight RGBA8.

Fragment invocations read the current slot, rather than a texture captured
at program upload. An empty slot yields [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49), a cube in a 2D sampler or a 2D texture in a cube sampler
is invalid, and provider read errors propagate. The program output and entire
reference draw scratch attachment are unpublished on error. No synchronous
provider read API means [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). The hardware GLSL emitter explicitly
rejects tex plans: merely emitting texture2D without a matching sampler-state
and provider contract would not establish correct rendering.

## APIs and tutorial

- [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.md)
- [fvm_graphics_texture_get_binding](FVM_GRAPHICS_TEXTURE_GET_BINDING.md)
- [Context3D.setTextureAt](AVM2_CONTEXT3D_SET_TEXTURE_AT.md)
- [Source-built SWF13 tutorial](../examples/actionscript/swf13_stage3d_draw/README.md)
- [C90 exact wire regression](../tests/graphics_tex_program.c)

A native caller creates and uploads packed texture storage, binds a token, links
the AGAL pair, supplies UV and calls program_run or drawTriangles. Release the
texture or bind the zero token when finished. No new provider ABI, implicit
mip generation, cross-face seam filtering, anisotropy, LOD bias, texture compression,
render-to-texture or physical GPU rendering is claimed.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_texture.h:100](../include/flashvm/graphics_texture.h#L100) |
| `fvm_graphics_texture_get_binding` | function | [include/flashvm/graphics_texture.h:108](../include/flashvm/graphics_texture.h#L108) |
| `fvm_graphics_texture_sample_face` | function | [include/flashvm/graphics_sampler.h:84](../include/flashvm/graphics_sampler.h#L84) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
