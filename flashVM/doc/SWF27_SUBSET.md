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

<a id="limited"></a>
## v0.2837 — Standard Constrained on the CPU

[Flash Player 16](https://community.adobe.com/questions-638/12-9-2014-release-flash-player-16-703502) ·
[Adobe](https://uploads-us-west-2.insided.com/adobedme-en/attachment/704345_chart.png) ·
[Context3DProfile](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DProfile.html)

The read-only `Context3DProfile.STANDARD_CONSTRAINED` string and direct
request require an effective FP16 caller. Enable software requests with
[fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md).
The default budget is zero. With the opt-in, for example:

```actionscript
plane.requestContext3D("software", Context3DProfile.STANDARD_CONSTRAINED);
```

Await `context3DCreate`, then check `plane.context3D.profile`. The two
Standard profiles use the same host policy but separate device generations.
Changing the profile retires the previous generation. Repeating the same
profile and budget reuses it. Loss restores the requested kind subject to
current policy. A disabled budget preserves an existing generation and raises
an asynchronous error. Hardware matching cannot select a CPU fallback.

CPU subset, texture side lengths in pixels, up to 1024 instructions per stage:

| AGAL2 | standardConstrained | standard |
| --- | --- | --- |
| vc / fc | 250 / 64 | 250 / 64 |
| vt / ft | 26 / 26 | 26 / 26 |
| v / fs | 8 / 8 | 10 / 16 |
| oc | oc0 | oc0–oc3 |
| od | — | ✓ |
| if / ddx / ddy | ✓ | ✓ |
| RGBA8 2D / Rectangle | 4096 | 4096 |
| RGBA16F 2D / Cube | 2048 | 2048 |

A rejected shader pair leaves the executable, memory charge and sampler bank
unchanged. Even a conditional write to v8 is rejected. Fixed-function D24S8
remains available. Resource and work limits still apply independently.
The 4096 side limit applies to uncompressed byte 2D and rectangle textures.
Half-float, cube and compressed texture restrictions remain separate.

[Profile tests](../tests/avm2_stage3d_matching_fp16.inc) ·
[Guest execution](../tests/avm2_stage3d_standard_constrained.inc) ·
[Plan admission](../src/capi/graphics_program.c).
Identical candidate programs are tested on both profiles. The guest draws
using v7, fs7, derivatives, flow and half floats under interpreter and JIT.
Mesa software shader tests do not establish physical GPU negotiation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP16` | enum constant | [include/flashvm/avm2_api_profile.h:36](../include/flashvm/avm2_api_profile.h#L36) |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:97](../include/flashvm/stage3d.h#L97) |
<!-- source-links:end -->
