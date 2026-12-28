# AGAL1 texture instructions and fs slots (R15/R16)

[Русский](GRAPHICS_AGAL_TEXTURE.ru.md) · [AGAL plan](GRAPHICS_PROGRAM.md) · [Reference sampler](GRAPHICS_SAMPLER.md) · [AS3](AVM2_CONTEXT3D_SET_TEXTURE_AT.md)

The shared C decoder admits fragment `tex destination,coordinate,fsN` in the same immutable AGAL1 plan. It validates the distinct 64-bit little-endian operand: 16-bit slot number (0–7), signed 8-bit LOD bias in eighths, reserved byte zero, type 5 and reserved bits, texture format, dimension, special flags, wrap, mip, filter. The admitted profile is RGBA8 (format 0), 2D (dimension 0) or cube (1), special flags zero, clamp/repeat (cube clamp only), nearest/linear filter, mip none/nearest/linear. Other dimensions, compressed/float/video formats, special flags, anisotropy, mixed per-axis wrap and vertex tex are unsupported. Different sampler state for one slot is rejected; per-instruction bias may differ. The layout follows the [AGAL developer guide](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf) (Sampler field format) and the [Adobe assembler's field shifts](https://github.com/Gamua/Starling-Framework/blob/master/starling/src/com/adobe/utils/AGALMiniAssembler.as). Invalid wire or varying linkage leaves the old pair unchanged.

Coordinate source lanes are xy for 2D or xyz for cube after swizzle, regardless of destination write mask; result is RGBA in [0,1]. Validation checks just the used source lanes and rejects uninitialized temporaries or missing vertex varying lanes. CPU invocation uses the common sampler at explicit LOD **zero plus signed bias** (clamped to available levels); there are no implicit screen derivatives yet. Mip none always selects zero. This also applies during indexed draws with perspective-interpolated coordinates. It does not claim Adobe GPU mip or seam equivalence.

The device maintains eight weak texture tokens, independent of program and constants, initialized empty. Bind live local 2D/cube or all-zero handle to unbind; an invalid bind changes nothing. Reconfiguration and program upload preserve slots; disposal and loss clear them. All referenced slots must have the right texture dimension and read support before execution or nonempty draw, including unused-by-discard instructions. Missing slot returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49); incompatible dimension [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); absent provider read [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Failed read or arithmetic leaves the shader output unchanged and the entire draw unpublished. No new provider ABI, memory allocation per sample, or native GPU objects.

A nonempty draw preflights sampler bindings and computes a conservative static read cost per fragment (1 or 4 texels, doubled for linear mip per instruction). Before executing each covered fragment that reaches the shader, the caller's work callback is charged that cost, and the per-draw maximum of 16,777,216 four-byte reads is enforced. An error rolls back all surfaces. Nontextured draw accounting is unchanged.

GLSL 1.20 and ESSL 1.00 emit matching sampler2D/samplerCube uniforms named fvm_fsN and texture2D/textureCube calls; nonzero bias is an exact fraction in source when mip is enabled. A future backend must set wrap, filtering, mip and coordinate/storage origin in the native API using the immutable metadata query. GLSL uses native implicit derivatives, unlike current CPU LOD. The text is independently compiled/rendered in software Mesa but not automatically submitted to a GPU by FlashVM.

## C reference

- [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.md)
- [fvm_graphics_texture_get_bound](FVM_GRAPHICS_TEXTURE_GET_BOUND.md)
- [fvm_graphics_program_sampler](FVM_GRAPHICS_PROGRAM_SAMPLER.md)

See [native tests](../tests/graphics_agal_texture_fixture.inc), [indexed quad](../tests/graphics_textured_draw_fixture.inc) and [source-built AS3 example](../examples/actionscript/swf13_stage3d_draw/README.md). [One-shot color RTT](GRAPHICS_RENDER_TEXTURE.md) can write the same texture format. Persistent AS3 target selection, RTT depth/stencil, automatic mip LOD, compressed ATF, sampler overrides, MSAA, real GPU integration and historical comparisons remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:139](../include/flashvm/graphics_program.h#L139) |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_sampler.h:107](../include/flashvm/graphics_sampler.h#L107) |
| `fvm_graphics_texture_get_bound` | function | [include/flashvm/graphics_sampler.h:113](../include/flashvm/graphics_sampler.h#L113) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
