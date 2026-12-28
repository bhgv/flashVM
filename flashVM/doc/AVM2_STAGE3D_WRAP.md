# AGAL1 independent U/V wrapping (FP13 / SWF24)

In v0.2779 the AGAL1 decoder admits separate 2D axis wrapping under an explicit
FP13 flag. AVM2 Program3D.upload determines the flag from the **calling**
ABC plan rather than the root or Context3D version. SWF23 and FP12-capped
callers cannot upload the extended wire modes even on a borrowed Program3D.

| Wrap nibble | U | V |
| --- | --- | --- |
| 0 | clamp | clamp |
| 1 | repeat | repeat |
| 2 | clamp | repeat |
| 3 | repeat | clamp |

This extends AGAL1, not AGAL2. Nibbles 4..15, cube wrapping, RectangleTexture
repeat, conflicting state within an fs slot and other reserved bits remain
rejected. Failed upload keeps the previous pair; failed sample preflight
keeps the output. CPU sampling and [`fvm_graphics_program_sampler`](../include/flashvm/graphics_program.h#L171) metadata
share the same nibble conversion. GLSL lowering still delegates sampler state
to the host.

Native API: [fvm_graphics_program_upload_options](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.md).
The original [fvm_graphics_program_upload](../include/flashvm/graphics_program.h#L68) retains baseline admission.
Guest API is implemented in 0.2781; physical GPU comparison remains open.

Verification: [C90](../tests/graphics_program_wrap.c) — asymmetric texture
colors, both axes, sampler metadata and transactional failure;
[ABC](../tests/avm2_stage3d_wrap.cpp) — 24 SWF23/24 combinations, API ceilings,
root orders and interpreter/JIT.

Historical / Исторические источники: [FP13 release notes](https://community.adobe.com/questions-638/4-8-2014-release-flash-player-13-700183) · [AGALMiniAssembler wire flags](https://github.com/Gamua/Starling-Framework/blob/master/starling/src/com/adobe/utils/AGALMiniAssembler.as).

**0.2780:** [Native fs state](GRAPHICS_PROGRAM_SAMPLER_STATE.md) — bank, ignoresampler, unified preflight/work; AS3 admission remains open.

**0.2781:** [Guest fs state](AVM2_CONTEXT3D_SET_SAMPLER_STATE.md) — FP11.6/SWF19, three classes, method and AGAL ignoresampler; FP13/SWF24 axes, CPU subset, GPU remains open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:171](../include/flashvm/graphics_program.h#L171) |
| `fvm_graphics_program_upload` | function | [include/flashvm/graphics_program.h:68](../include/flashvm/graphics_program.h#L68) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:87](../include/flashvm/graphics_program.h#L87) |
<!-- source-links:end -->
