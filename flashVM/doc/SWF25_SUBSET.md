# SWF25 container and exact targets (R26)

[Русский](SWF25_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF21–24](SWF24_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

Version 0.2795 admits SWF25 FWS/CWS/ZWS with AUTO/maximum FP14 (1400).
See the [historical Flash Player release](https://community.adobe.com/questions-638/6-10-14-release-flash-player-14-700979)
and [SWF version chart](https://github.com/ruffle-rs/ruffle/wiki/SWF-version-chart).
This is a container and target extension, not a complete FP14 catalogue.

The [shared target table](../../common/as3profile/swf_levels.inc) applies
to the C API, native-name gate and C99 compiler. Explicit FP14 requests
are still capped by each plan's own container. Imported movies, workers
and failed replacements do not inherit/promote the root's ceiling.
ABI, verifier ABC 46.16, supported tags, AVM1 policy and budgets are
unchanged. SWF26+, unknown tags/ABC and unknown profile numbers are
rejected without replacing the canonical movie.

[Linker](../../linker/swl_link_abc_movie_ex.md) and
[C99 compiler](../../disVM/compiler/dvm_compile_as3_project_ex.md) now
emit exact SWF9–25 FWS/CWS and SWF13–25 ZWS (encoder enabled).
The Limbo IDE Exact request decoder previously ended at SWF17 even
though the encoder accepted newer targets; derive both bounds from
the same inclusive range 9–25, preserving the existing wire cells.
See [IDE example](../../ide/dis/examples/as3-target/README.md).

## Validation

- Native C90/C++98 host: [independent container matrix](../tests/avm2_container_versions.cpp),
  10,982 cases with interpreter and native JIT; API profile historical
  and synchronization, Stage3D and GameInput catalogues.
- Strict C99 linker and compiler, enabled and disabled LZMA SDK;
  exact SWL output (47/34 movies), independent raw ZWS checks; 156
  Coco/R-authored movies SWF13–25 in three encodings with 312 executions.
- Limbo bridge source/example updated; actual Dis worker execution
  remains deferred.

AGAL2, Standard profile negotiation, float textures, multiple render
targets, historical player/physical device comparisons and outstanding
R25 acceptance remain open. No Standard capability is advertised here.

## 0.2828 · Stage3D

[Standard / AGAL2](GRAPHICS_AGAL2.md#guest-standard-02828) · [fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md)

0.2831 · [Context3D.setRenderToTexture · MRT](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md#mrt)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:97](../include/flashvm/stage3d.h#L97) |
<!-- source-links:end -->
