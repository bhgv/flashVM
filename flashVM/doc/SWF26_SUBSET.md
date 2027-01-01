# SWF26 and Flash Player 15 (R27)

**0.3060.** [Context3D.maxBackBufferWidth / maxBackBufferHeight](AVM2_CONTEXT3D_BUFFER_LIMITS.md). The FP15 limits apply per axis and belong to one context.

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

<a id="preserve"></a>
## v0.2833 — FP15 texture clear and D24S8 reuse

FP15 must be effective both when selecting a texture and when drawing
or calling `drawToBitmapData`. Older callers still require a nonempty clear.
An older caller attaching an MRT output restores that requirement for the scope.
Feedback, format restrictions, upper bounds and work charges still apply.
The public C render-target functions retain their original fresh-depth semantics.

For example, after `setRenderToTexture(a, true)`, call
`clear(1, 0, 0, 1, 0, 173, 7)`, then `setRenderToTexture(b, true)`.
When both selections qualify and dimensions and actual sample counts match,
the CPU device transfers the same D24S8 allocation. The color of b is its own.
A mask of 1 clears only color, 2 only depth, 4 only stencil. Explicitly clear
whenever the content of an attachment is unknown. A depth-disabled target,
size/sample change, backbuffer transition, reconfiguration, disposal or loss
ends reuse. New D24S8 starts at depth 1 and stencil 0. No cache survives a gap.

The [guest regression](../tests/avm2_stage3d_preserve.inc) checks SWF25 and
SWF26 closures sharing a device, every depth/stencil sample, RGBA8 and RGBA16F,
rejected faces, memory exhaustion, independent masks, readback, draw and loss.
[Selection](../src/avm2/stage3d_render_target.cpp) · [CPU attachment](../src/capi/graphics_target.c).
Hardware drivers and AIR/mobile policy require separate validation.

<a id="zoom"></a>
## v0.2834 — Stage zoom and device coordinates

Publish the logical viewport with [`fvm_stage_set_viewport`](../include/flashvm/stage.h#L44). Compute its
layout with [`fvm_stage_get_layout`](../include/flashvm/stage.h#L68), then use [fvm_host_stage_transform](FVM_HOST_STAGE_TRANSFORM.md)
with the actual output size. Physical-only zoom must not synthesize a logical
resize. Events in window units use the same logical extents for both pairs.

The [SDL presentation path](../frontend/common/sdl_window_stage.inc) and
[event queue](../frontend/common/sdl_window.c) share this contract.
[Stage tests](../tests/avm1_stage.c) cover all four layout policies, origins and
independent rounding. [MovieClip tests](../tests/host_layers.c) check hits and
misses at 100%, 125%, 150% and 175%. The host supplies the extents. Browser
integration and AIR-specific density flags are outside this helper.

[fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.md) · [Stage3D HiDPI / zoom](SWF29_SUBSET.md#scale).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP15` | enum constant | [include/flashvm/avm2_api_profile.h:35](../include/flashvm/avm2_api_profile.h#L35) |
| `fvm_host_stage_transform` | function | [include/flashvm/host.h:38](../include/flashvm/host.h#L38) |
| `fvm_stage_get_layout` | function | [include/flashvm/stage.h:68](../include/flashvm/stage.h#L68) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
| `fvm_stage_set_viewport` | function | [include/flashvm/stage.h:44](../include/flashvm/stage.h#L44) |
<!-- source-links:end -->
