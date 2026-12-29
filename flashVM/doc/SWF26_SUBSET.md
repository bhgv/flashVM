# SWF26 and Flash Player 15 (R27)

[Русский](SWF26_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF25](SWF25_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

The [Adobe release notes](https://community.adobe.com/questions-638/12-9-2014-release-flash-player-15-703501)
describe the FP15 changes. This page tracks the tested FlashVM subset separately
from AIR mobile features and physical device qualification.

<a id="targets"></a>
## v0.2832 — SWF26 targets and FP15 caller profiles

For SWF26, AUTO resolves to FP15 (1500). Select [`FVM_AVM2_API_FP15`](../include/flashvm/avm2_api_profile.h#L35) before
loading to set that upper bound explicitly. A SWF25 caller still sees at most FP14
even with a SWF26 root. Unknown profile values, SWF27+, new ABC revisions
and AVM1 payloads in SWF26 remain rejected. The ABC 46.16 verifier, supported
tags and resource budgets are unchanged. Historical API coverage is partial.

The [shared table](../../common/as3profile/swf_levels.inc) sets the ceilings.
Use [SWL](../../linker/swl_link_abc_movie_ex.md) or the
[C99 service](../../disVM/compiler/dvm_compile_as3_project_ex.md), for example
`swl abc out.swf init.abc --swf-version 26 --zws`. Without the encoder,
omit `--zws` for CWS or use `--uncompressed` for FWS. No automatic downgrade.

[Matrix](../tests/avm2_container_versions.cpp) covers 20 profiles × 18 × 18
SWF pairs × two engines. [Linker playback](../tests/avm2_container_linker.py)
runs 50 files with ZWS and 36 without. [Compiler playback](../../disVM/compiler/tests_as3_target_playback.py)
checks 14 versions × two scene modes × two optimization modes × three formats,
including independent decompression and rejected replacements.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP15` | enum constant | [include/flashvm/avm2_api_profile.h:35](../include/flashvm/avm2_api_profile.h#L35) |
<!-- source-links:end -->
