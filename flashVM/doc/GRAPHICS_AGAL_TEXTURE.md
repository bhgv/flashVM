# AGAL1 texture instructions and fs slots (R15/R16)

[Русский](GRAPHICS_AGAL_TEXTURE.ru.md) · [AGAL plan](GRAPHICS_PROGRAM.md) · [Reference sampler](GRAPHICS_SAMPLER.md) · [AS3](AVM2_CONTEXT3D_SET_TEXTURE_AT.md)

The shared C decoder admits fragment `tex destination,coordinate,fsN` in the same immutable AGAL1 plan. It validates the distinct 64-bit little-endian operand: 16-bit slot number (0–7), signed 8-bit LOD bias in eighths, reserved byte zero, type 5 and reserved bits, texture format, dimension, special flags, wrap, mip, filter. The admitted profile is RGBA (format 0), DXT1 (1), DXT5 (2), 2D (dimension 0) or cube (1), special flags zero, clamp/repeat (cube clamp only), nearest/linear filter, mip none/nearest/linear. Other dimensions, other compressed/float/video formats, special flags, anisotropy, mixed per-axis wrap and vertex tex are unsupported. Different sampler state for one slot is rejected; per-instruction bias may differ. The layout follows the [AGAL developer guide](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf) (Sampler field format) and the [Adobe assembler's field shifts](https://github.com/Gamua/Starling-Framework/blob/master/starling/src/com/adobe/utils/AGALMiniAssembler.as). Invalid wire or varying linkage leaves the old pair unchanged.

Coordinate source lanes are xy for 2D or xyz for cube after swizzle, regardless of destination write mask; result is RGBA in [0,1]. Validation checks just the used source lanes and rejects uninitialized temporaries or missing vertex varying lanes. A standalone CPU invocation still uses explicit LOD **zero plus signed bias** (clamped to available levels), because it has no screen geometry. Indexed rasterization uses implicit LOD for mipmapped samplers; mip none always selects zero.

## Reference implicit mip LOD

For each covered pixel, the rasterizer extrapolates perspective-correct varyings at the same triangle's pixel center, one pixel right and one pixel down, even outside the coverage or scissor. The three register sets execute the same validated plan in instruction order; this accounts for coordinate transforms, swizzles and dependent texture reads. Only the center may publish color/depth/stencil. Helper KIL does not suppress later coordinate calculation.

For 2D textures, use the larger Euclidean length of the two coordinate differences, after scaling by the base width/height and **before** clamp or repeat. LOD is log2 of that length, plus the signed bias in eighths. Cube directions are projected onto the dominant face of the center direction before evaluating the footprint; a helper crossing its projection plane conservatively selects the coarsest level. A zero footprint selects the base even with finite bias. Invalid extrapolation or undefined helper-only arithmetic removes that helper; with neither helper the invocation falls back to LOD zero plus bias. Actual center errors and provider-read errors abort the entire draw. Existing nearest/linear mip interpolation and level bounds are retained.

See the [AGAL evaluator](../src/capi/agal_eval.c), [footprint calculation](../src/capi/agal_sample.c) and [rasterizer](../src/capi/graphics_draw_raster.c). This deterministic forward-difference reference is not exact GPU 2×2 quad derivatives, anisotropic filtering or seamless cube filtering. It introduces no public ABI change.

The device maintains eight weak texture tokens, independent of program and constants, initialized empty. Bind live local 2D/cube or all-zero handle to unbind; an invalid bind changes nothing. Reconfiguration and program upload preserve slots; disposal and loss clear them. All referenced slots must have matching texture dimension, logical encoding and read support before execution or nonempty draw, including unused-by-discard instructions. Missing slot returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49); incompatible dimension or encoding [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); absent provider read [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Failed provider read or center arithmetic leaves the shader output unchanged and the entire draw unpublished. No new provider ABI, memory allocation per sample, or native GPU objects.

A nonempty draw preflights sampler bindings and computes a conservative static read cost per fragment (1 or 4 texels, doubled for linear mip per instruction). When any mipmapped sample is present the static read count covers all three lanes, including earlier non-mip reads; the work callback also charges two helper instruction visits per fragment instruction. Before executing each covered fragment that reaches the shader, the caller's work callback is charged that cost, and the per-draw maximum of 16,777,216 four-byte reads is enforced. An error rolls back all surfaces. Nontextured draw accounting is unchanged.

GLSL 1.20 and ESSL 1.00 emit matching sampler2D/samplerCube uniforms named fvm_fsN and texture2D/textureCube calls; nonzero bias is an exact fraction in source when mip is enabled. A future backend must set wrap, filtering, mip and coordinate/storage origin in the native API using the immutable metadata query. GLSL uses native implicit derivatives; exact GPU parity with the CPU reference remains unverified. The text is independently compiled/rendered in software Mesa but not automatically submitted to a GPU by FlashVM.

## C reference

- [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.md)
- [fvm_graphics_texture_get_bound](FVM_GRAPHICS_TEXTURE_GET_BOUND.md)
- [fvm_graphics_program_sampler](FVM_GRAPHICS_PROGRAM_SAMPLER.md)

See [native tests](../tests/graphics_agal_texture_fixture.inc), [indexed quad](../tests/graphics_textured_draw_fixture.inc), [implicit LOD pixel oracles](../tests/graphics_lod_fixture.inc) and [source-built AS3 example](../examples/actionscript/swf13_stage3d_draw/README.md). [One-shot color RTT](GRAPHICS_RENDER_TEXTURE.md) can write ordinary RGBA textures. Persistent AS3 target selection, D24S8 and CPU backbuffer/RTT MSAA are supported. Extended ATF, sampler overrides, real GPU integration and historical comparisons remain open.

The fs encoding must match the logical texture encoding before publication. GLSL and CPU use expanded RGBA8 data. [fvm_graphics_program_sampler_encoding](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:212](../include/flashvm/graphics_program.h#L212) |
| `fvm_graphics_program_sampler_encoding` | function | [include/flashvm/graphics_program.h:221](../include/flashvm/graphics_program.h#L221) |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_sampler.h:109](../include/flashvm/graphics_sampler.h#L109) |
| `fvm_graphics_texture_get_bound` | function | [include/flashvm/graphics_sampler.h:115](../include/flashvm/graphics_sampler.h#L115) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
