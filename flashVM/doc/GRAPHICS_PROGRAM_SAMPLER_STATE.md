# Stage3D effective sampler state

**0.2806:** [Full native AGAL2 bank](GRAPHICS_AGAL2.md#samplers-02806) has 16 slots through additive functions. The old APIs remain eight-slot; all effective states reset on loss.

The v0.2780 native stage introduces an eight-slot fs bank in GraphicsDevice,
without changing public struct layouts. Initial values are repeat on both
axes, nearest, no mip. A normal shader bind copies its referenced fs state
without modifying other slots. The AGAL ignoresampler bit (bit 2 in the
special nibble) preserves the bank under the explicit
[`FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE`](../include/flashvm/graphics_program.h#L80) option; other special bits remain rejected.
A failed upload/bind leaves the bank unchanged. Successful reupload of the
currently bound pair also applies its non-ignore state (explicit reference
implementation contract).

[`fvm_graphics_program_sampler`](../include/flashvm/graphics_program.h#L212) returns the **declared** program state;
[`fvm_graphics_program_get_sampler_state`](../include/flashvm/graphics_program.h#L110) returns the **effective** context
state. An explicit invocation of an unbound program uses its declared state
(or the bank for ignoresampler). Null program binding does not reset the bank.
Lost devices reject the API.

CPU preflight, tex, mip/LOD selection and the read/helper work accounting
share the same state snapshot. Cube requires clamp/clamp; RectangleTexture
requires clamp/clamp and no mip. Incompatible state is rejected before output.
No GPU claim is made.

[Set](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.md) ·
[Get](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE.md) ·
[Upload flags](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.md).
[Native test](../tests/graphics_program_sampler_state.c): program transitions,
independent slots, override, ignore, reupload, actual colors, raster neighbors,
budget, NPOT restrictions, loss and rejected arguments.
[Guest API implemented in 0.2781](AVM2_CONTEXT3D_SET_SAMPLER_STATE.md).

[Historical contract / Исторический контракт](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#setSamplerStateAt()).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE` | macro / define | [include/flashvm/graphics_program.h:80](../include/flashvm/graphics_program.h#L80) |
| `fvm_graphics_program_get_sampler_state` | function | [include/flashvm/graphics_program.h:110](../include/flashvm/graphics_program.h#L110) |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:212](../include/flashvm/graphics_program.h#L212) |
<!-- source-links:end -->
