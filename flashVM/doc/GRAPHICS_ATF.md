# Legacy ATF raw block import (R14)

[Русский](GRAPHICS_ATF.ru.md) · [C header](../include/flashvm/graphics_atf.h) · [Tutorial](../examples/embedding/graphics_atf/README.md)

Adobe Texture Format bundles alternative GPU encodings of the same mip
chain. The reference graphics device imports the **legacy unversioned raw**
format 3 (DXT1 RGB) or 5 (DXT5 RGBA), with no external decoder or GPU.
See the pinned [Adobe DDS-to-ATF converter](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp)
for framing/face order and [Khronos Data Format, chapter 18](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf)
for BC color and alpha rules. Implementation and fixtures here are original.

The 24-bit BE declared length excludes the first six bytes. The next four
bytes specify face/format flags, width/height exponents <=11 and a positive
mip count within the full chain. Each face is followed by its mip levels,
each containing three length-prefixed raw ranges: DXT, PVRTC, ETC1.
All lengths are validated, including nonempty skipped alternatives, but
only DXT pixels are decoded. Zero DXT in any encoded level is unsupported.
A cube must be square; legacy negative-then-positive face order maps to
the common positive-then-negative face tokens. Pixel rows are decoded in
stored order, clipped to logical dimensions even for 1x1 and 2x2 mips.

The decoder expands RGB565, uses deterministic integer interpolation and
straight RGBA8 (opaque DXT1 including its black fourth selector; BC3 alpha
selectors independent of color). Native GPU-specific rounding can differ.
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

Logical DXT1/DXT5 textures require matching ATF; ordinary RGBA can import either as converted RGBA. [AS3 COMPRESSED](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) accepts synchronous DXT1. Extended ATF, JPEG XR/LZMA, PVRTC/ETC decode, sparse streaming, COMPRESSED_ALPHA, async, historical validation and GPU compressed storage remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_probe` | function | [include/flashvm/graphics_atf.h:52](../include/flashvm/graphics_atf.h#L52) |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:71](../include/flashvm/graphics_atf.h#L71) |
<!-- source-links:end -->
