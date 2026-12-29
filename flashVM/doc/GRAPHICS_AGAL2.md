# Native AGAL2 subset (R26)

[Русский](GRAPHICS_AGAL2.ru.md) · [AGAL1](GRAPHICS_PROGRAM.md) ·
[SWF25](SWF25_SUBSET.md) · [Roadmap](SWF13_3D_ROADMAP.md)

0.2796: explicit opt-in via
[`FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET`](../include/flashvm/graphics_program.h#L85) in
[fvm_graphics_program_upload_options](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.md).
The version-2 header is preserved in each stage's immutable checked IR.
The [Adobe AGAL register table](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf#page=1152)
documents 26 temporary registers in each AGAL2 stage.

| Resource | AGAL1 | Native AGAL2 subset |
| --- | --- | --- |
| Temporary registers per stage | 8 | 26 |
| Instructions per stage | 200 | 200 (current bound) |
| vc / fc / varyings | 128 / 28 / 8 | Unchanged |
| Color output | 1 | 1 |
| Shader operations | existing AGAL1 subset | same operations |

All direct temporary operands and indirect vertex indices are checked
against the exact stage version, including write masks and initialization.
The same shared evaluator handles direct/bound/raster invocations; source
lowering declares the correct bank in GLSL120 and ESSL100. No public
input/output struct changes. The fixed plan grows only by version metadata;
temporary execution storage remains bounded. A version-one stage never
receives extra registers by setting this flag. Stages are individually
versioned; mixed pairs are permitted if independently verified and linked.
The legacy upload and constrained devices refuse AGAL2; a failure
retains the previous pair. Unknown version and new unsupported opcodes
remain rejected, with no silent demotion to version one. The guest
Program3D path does not set this opt-in.

## Validation

[Generated C90 tests](../tests/graphics_program_agal2.c) cover 162
stage/version/register combinations and 52 uninitialized lane cases,
including legacy upload and constrained refusal. A genuine AGAL2 pair
uses vt25 as a relative vc matrix index and ft25 in tex. The CPU reference
and independent [Mesa EGL oracle](../tests/graphics_program_mesa.py)
on GLSL120 and ESSL100 return the same RGBA (64,96,128,255).
Regression tests: AGAL1 arithmetic, masks, constants, sampler state,
wrap, constrained, draw (mip/RTT), render target, multisample and device.

This is not Standard-profile support. Expanded constant/varying and
instruction budgets, flow control, derivatives, MRT, float textures,
guest admission and real hardware remain open. R25 acceptance remains
open, as do the deferred provider integrations.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET` | macro / define | [include/flashvm/graphics_program.h:85](../include/flashvm/graphics_program.h#L85) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:94](../include/flashvm/graphics_program.h#L94) |
<!-- source-links:end -->
