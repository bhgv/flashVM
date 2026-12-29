# Portable RGBA8 reference sampler

[Русский](GRAPHICS_SAMPLER.ru.md) · [Storage](GRAPHICS_TEXTURE.md) · [C89 example](../examples/embedding/graphics_textures/README.md)

The native CPU reference sampling layer uses the existing checked packed RGBA8 layout and optional geometry buffer-read callback. It works without a window or configured render surface. It does not create GPU resources, modify the texture, generate mipmaps, or add a provider ABI extension.

Initialize [`FVM_GraphicsSamplerState`](../include/flashvm/graphics_sampler.h#L60) with [`fvm_graphics_sampler_init`](../include/flashvm/graphics_sampler.h#L72): clamp both axes, nearest texel, mip zero. The state has exact `struct_size`; all selectors are validated. Coordinates and explicit LOD must be finite. For a face, normalized coordinates start at the top-left, U increases rightward and V downward. Clamp clips each coordinate to [0,1]; repeat first subtracts its floor. Nearest selects floor(U*width), floor(V*height), with indices addressed at the edge. Linear uses texel centers: U*width-0.5 and V*height-0.5, interpolates the four neighboring texels, and addresses each index separately (including across repeat seams). Each RGBA byte is normalized by 255; no sRGB conversion, premultiplication or alpha correction. The result is four floats in [0,1].

Mip modes: NONE selects zero; NEAREST rounds the explicitly supplied LOD to the nearest level (ties upward); LINEAR blends adjacent levels. LOD is clamped to the available chain. Linear texel filtering plus linear mip filtering is trilinear. There are no implicit derivatives, anisotropic filtering or automatic mip generation.

The face entry accepts 0 for 2D and 0..5 for cube. The cube direction entry requires both address selectors CLAMP, six square faces and a nonzero finite XYZ direction. It projects onto the largest absolute component (ties X, then Y, then Z). Below, M is the absolute dominant component; transform the two entries to normalized coordinates with (entry/M+1)/2:

| Face | U numerator | V numerator |
| --- | --- | --- |
| +X (0) | -Z | -Y |
| -X (1) | Z | -Y |
| +Y (2) | X | Z |
| -Y (3) | X | -Z |
| +Z (4) | X | -Y |
| -Z (5) | -X | -Y |

Bilinear samples stay within the selected face; no seamless cross-face smoothing. Direct face sampling permits repeat even for cubes.

All calls are synchronous on the device owner thread; provider callbacks must not re-enter the device. No allocation, retained pointers or surface writes. Up to eight 4-byte reads per sample. Invalid input, stale/foreign/wrong-type token or selector returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Missing provider read support returns [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48); provider errors propagate unchanged. Sampling output remains unchanged on every error.

- [fvm_graphics_sampler_init](FVM_GRAPHICS_SAMPLER_INIT.md)
- [fvm_graphics_texture_sample_face](FVM_GRAPHICS_TEXTURE_SAMPLE_FACE.md)
- [fvm_graphics_texture_sample_cube](FVM_GRAPHICS_TEXTURE_SAMPLE_CUBE.md)

[Native pixel and provider tests](../tests/graphics_sampler_fixture.inc) cover filtering, levels, cube orientation, negative coordinates, bounds and injected read failure. [AGAL tex and native/guest slot bindings](GRAPHICS_AGAL_TEXTURE.md) now use this reference primitive; [One-shot native color RTT](GRAPHICS_RENDER_TEXTURE.md) is available; persistent AS3 targets, RTT depth/stencil, automatic LOD, GPU and historical pixel matching remain open.

Since 0.2822 [RGBA16F](GRAPHICS_TEXTURE.md#rgba16f-storage-02822) selects actual finite half values instead of normalizing bytes. Up to eight 8-byte reads, same address/filter/mip rules; interpolate in double and return float. No byte conversion, normalization or color clamping.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_sampler_init` | function | [include/flashvm/graphics_sampler.h:72](../include/flashvm/graphics_sampler.h#L72) |
| `fvm_graphics_texture_sample_cube` | function | [include/flashvm/graphics_sampler.h:99](../include/flashvm/graphics_sampler.h#L99) |
| `fvm_graphics_texture_sample_face` | function | [include/flashvm/graphics_sampler.h:87](../include/flashvm/graphics_sampler.h#L87) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
