# Legacy ATF raw block import (R14)

[Русский](GRAPHICS_ATF.ru.md) · [C header](../include/flashvm/graphics_atf.h) · [Tutorial](../examples/embedding/graphics_atf/README.md)

Adobe Texture Format bundles alternative GPU encodings of the same mip
chain. The reference graphics device imports the **legacy unversioned raw**
format 3 (opaque DXT1/ETC1 RGB) or 5 (DXT5 or dual ETC1 RGBA), with no external decoder or GPU.
See the pinned [Adobe DDS-to-ATF converter](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp)
for framing/face order and [Khronos Data Format, chapter 18](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf)
for BC color and alpha rules. Implementation and fixtures here are original.

The 24-bit BE declared length excludes the first six bytes. The next four
bytes specify face/format flags, width/height exponents <=11 and a positive
mip count within the full chain. Each face is followed by its mip levels,
each containing three length-prefixed raw ranges: DXT, PVRTC, ETC1.
All lengths are validated, including nonempty skipped alternatives.
The decoder prefers a complete DXT representation; for tags 3 and 5, missing DXT in any face/mip permits a complete ETC1 representation. Never mix platform mips. PVRTC remains undecoded.
A cube must be square; legacy negative-then-positive face order maps to
the common positive-then-negative face tokens. Pixel rows are decoded in
stored order, clipped to logical dimensions even for 1x1 and 2x2 mips.

The decoder expands RGB565, uses deterministic integer interpolation and
straight RGBA8 (opaque DXT1 including its black fourth selector; BC3 alpha
selectors independent of color). Native GPU-specific rounding can differ. ETC1 follows [Khronos Data Format chapter 21](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf#page=248): individual/differential, flip, two RGB endpoints, eight modifier tables, column-major BE selector planes and component clamp; tag 3 alpha=255. Tag 5 uses two full planes per face/mip, RGB blocks first and alpha blocks second (not interleaved). Alpha is the red channel of the second decoded RGB plane; both planes independently apply the block rules. This layout is corroborated by the [Adobe converter](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp), [OpenFL texture upload](https://github.com/openfl/openfl/blob/c7d2ab50fff75491070ecbc131b761ba25e82c46/src/openfl/display3D/textures/Texture.hx) and [OpenFL sampler lowering](https://github.com/openfl/openfl/blob/c7d2ab50fff75491070ecbc131b761ba25e82c46/src/openfl/display3D/_internal/AGALConverter.hx). No additional full-size plane allocation. Invalid differential endpoint outside 0..31 is rejected during upload before publication. Probe checks framing and representation completeness, not block contents; guest work charging precedes decoding.
The parser never allocates, and it admits an ATF prefix inside a larger
stable buffer. The upload stages one full destination texture, reads the
old mip tail if necessary, decodes all admitted levels and submits one
failure-atomic provider buffer upload. No intermediate subresource becomes
visible. The caller supplies an explicit scratch cap; retained storage
charges and texture handles do not change. On success a selected MSAA
target is marked dirty for lazy color expansion.

- [fvm_graphics_atf_probe](FVM_GRAPHICS_ATF_PROBE.md): validate metadata and exact prefix.
- [fvm_graphics_texture_upload_atf](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.md): transactional decode/upload.
- [Native test](../tests/graphics_atf.c): independent block bytes, alpha modes, mip tail, cube order, malformed inputs and limits.

Logical DXT1/DXT5 textures require matching ATF; ordinary RGBA can import either as converted RGBA. [AS3 COMPRESSED](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) accepts synchronous raw ATF tag 3 (DXT1 or complete ETC1). Extended ATF, JPEG XR/LZMA, PVRTC decode, sparse streaming, guest COMPRESSED_ALPHA, async, historical validation and GPU compressed storage remain open. [Adobe API reference](https://help.adobe.com/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DTextureFormat.html#COMPRESSED_ALPHA) places COMPRESSED_ALPHA at FP11.4/AIR 3.4 (R23), not FP11.0/SWF13; keep the baseline guest gate unchanged.

[ETC1 test](../tests/graphics_atf_etc_fixture.inc): exact colors for all tables, split modes, cube, 1×1, whole-representation selection and rollback on invalid late mip. [Independent Mesa test](../tests/graphics_atf_etc_mesa.py) compares 32 opaque and 32 dual-plane pixels with GL_OES_compressed_ETC1_RGB8_texture. On Linux with Python 3 and Mesa EGL/GLES2 run:

```sh
python3 flashVM/tests/graphics_atf_etc_mesa.py
```

[Dual ETC1 tests](../tests/graphics_atf_etc_alpha_fixture.inc) cover independent RGB and alpha plane order, red selection, two-block row, cube/mip clipping, incompatible tokens, exact cap and late rollback; [AGAL matching sampler](../tests/graphics_agal_texture_fixture.inc) reuses the same logical DXT5 texture after replacing BC3 with dual ETC1. Mesa llvmpipe: 64/64 exact pixels. Exit 77 means unavailable driver/extension; this is a software GL oracle, not FlashVM hardware backend integration.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_probe` | function | [include/flashvm/graphics_atf.h:57](../include/flashvm/graphics_atf.h#L57) |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:80](../include/flashvm/graphics_atf.h#L80) |
<!-- source-links:end -->
