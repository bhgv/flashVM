# Explicit reference blend factors (R16)

[Русский](GRAPHICS_BLEND.ru.md) · [Indexed draw](GRAPHICS_DRAW.md) ·
[AS3](AVM2_CONTEXT3D_BLEND.md) · [C90 tutorial](../examples/embedding/graphics_draw/README.md)

A reference draw device accepts separate source and destination multipliers.
All four source lanes are clamped to [0,1] and destination RGBA8 is normalized
to [0,1]. Each multiplier is evaluated from the original source/destination
snapshot, before modifying any lane. The additive equation per lane is
`clamp(source * sourceFactor + destination * destinationFactor)`; round to
nearest RGBA8 using the existing reference convention. Color mask applies
after blending, discard/depth/stencil rejection produces no color write.
This explicit formula is distinct from the original straight-alpha normalized
source-over mode; e.g. half-alpha red over opaque blue with sourceAlpha and
oneMinusSourceAlpha yields RGBA (128,0,128,191), not alpha 255.

Factors are ZERO, ONE, SOURCE_COLOR, ONE_MINUS_SOURCE_COLOR, SOURCE_ALPHA,
ONE_MINUS_SOURCE_ALPHA, DESTINATION_COLOR, ONE_MINUS_DESTINATION_COLOR,
DESTINATION_ALPHA, ONE_MINUS_DESTINATION_ALPHA. Color factors use the current
lane; alpha factors use the original alpha for every lane. The stored legacy
pipeline blend field is unchanged. Read explicit state with the separate
getter. Configure/loss or successful explicit whole-state set_pipeline
disables factor mode (default ONE/ZERO); field edits for mask, depth, culling
and scissor preserve it. Provider ABI v1 remains unchanged. This optional
reference state needs read/replace backbuffer callbacks; there is no automatic
GPU fallback or provider factor submission.

- [fvm_graphics_device_set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md)
- [fvm_graphics_device_get_blend_factors](FVM_GRAPHICS_DEVICE_GET_BLEND_FACTORS.md)

[Native exact-byte tests](../tests/graphics_draw.c). Physical GPU, multisample
blending, independent Adobe comparison and render-target formats remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_get_blend_factors` | function | [include/flashvm/graphics_blend.h:58](../include/flashvm/graphics_blend.h#L58) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_blend.h:49](../include/flashvm/graphics_blend.h#L49) |
<!-- source-links:end -->
