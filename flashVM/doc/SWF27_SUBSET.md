# SWF27 and Flash Player 16 (R28)

[Русский](SWF27_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF26](SWF26_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2835 — SWF27 toolchain and FP16 ceiling

AUTO selects FP16 (1600) for SWF27. Explicit [`FVM_AVM2_API_FP16`](../include/flashvm/avm2_api_profile.h#L36) caps
each calling plan at its own container level. SWF26 retains its FP15 ceiling
even when loaded by SWF27. [Shared levels](../../common/as3profile/swf_levels.inc).
ABC 46.16, supported tags, AVM1 admission and memory budgets are unchanged.
SWF28+, unknown profiles and unsupported replacements fail before publication.
The FP16 API catalogue remains partial.

[SWL](../../linker/swl_link_abc_movie_ex.md) and the [C99 compiler](../../disVM/compiler/dvm_compile_as3_project_ex.md)
emit SWF9–27 FWS/CWS and SWF13–27 ZWS with the encoder enabled.
For example, `swl abc out.swf init.abc --swf-version 27 --zws`.
[Plan matrix](../tests/avm2_container_versions.cpp) covers 21 profiles ×
19 × 19 version pairs × two engines. [Linker playback](../tests/avm2_container_linker.py)
covers 53 files with ZWS and 38 without. [Compiler playback](../../disVM/compiler/tests_as3_target_playback.py)
checks 15 versions × two scene modes × two optimization modes × three formats,
including independent decompression and malformed replacements.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP16` | enum constant | [include/flashvm/avm2_api_profile.h:36](../include/flashvm/avm2_api_profile.h#L36) |
<!-- source-links:end -->
