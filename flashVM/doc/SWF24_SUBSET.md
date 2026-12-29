# SWF21–24 container and exact toolchain targets (R24)

[Русский](SWF24_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[Previous subset](SWF20_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

Version 0.2772 extends the admitted **container subset**, not the complete
catalogue of Flash Player 11.8–13. Each movie retains its own ceiling and
requested profile. The historical [SWF version chart](https://github.com/ruffle-rs/ruffle/wiki/SWF-version-chart)
identifies these player versions.

| SWF | AUTO / maximum | Encodings |
| --- | --- | --- |
| 21 | FP11.8 (1108) | FWS, CWS, ZWS |
| 22 | FP11.9 (1109) | FWS, CWS, ZWS |
| 23 | FP12 (1200) | FWS, CWS, ZWS |
| 24 | FP13 (1300) | FWS, CWS, ZWS |

AUTO and explicit selection use a common version table. Invalid profile
identifiers (including gaps between 11.9 and 12) fail without changing
the selection. A stricter explicit profile remains effective even for a
newer movie. An older embedded/loaded/worker movie is not promoted by
a newer root. The previous ABI, verifier (ABC 46.16), supported tags and
budgets remain unchanged. Other bytecode, unknown tags, SWF25+ and AVM1
in newer containers are still rejected, with transactional root retention.

SWL 0.3.38 and the C99 compiler produce exact SWF9–24 FWS/CWS and SWF13–24
ZWS (when enabled). The legacy SWF9 defaults and winding-dependent SWF10
remain unchanged. Compiler native-entry and Limbo IDE worker validation
accept the same range; no wire cell changes. This does not claim
baselineExtended, RectangleTexture, ATF v2, GameInput, or other new
R24 APIs. Each needs its own semantic and version-gate tests.

## Verified on Linux x86-64

- Strict C90/C++98 headless VM build, 1074 sources. 9216 independent-plan
  combinations: 16 root × 16 detached × 18 requested profiles × 2 engines,
  with actual JIT entries, no fallback, GC and rollback.
- Legacy name oracle: 35490 exact gates and 180 synchronization gates.
- Linker C99: validations, source-built ABC/SWLP1/SWC with exact target,
  independent zlib/lzma checks, FWS/CWS with encoder disabled; 44 linker
  files with ZWS and 32 without, both engines.
- Native Coco/R C99 service tested with and without LZMA. Independent
  playback of 144 compiled SWF13–24 movies (12 versions × 2 scene modes ×
  2 optimizer settings × 3 encodings), 288 engine executions. Test rejects
  malformed, oversize and future headers without replacing prior movies.

These are host-side manual GCC/G++ builds using the existing source-built
Coco/R compiler, not a CMake or physical device/foreign OS acceptance run.
Complete Dis worker runtime/graphical selector, external historical
reference comparison and R24/R25 acceptance remain open.

```sh
python3 flashVM/tests/avm2_container_linker.py PATH_TO_FLASHVM_TEST PATH_TO_SWL
python3 disVM/compiler/tests_as3_target_playback.py --compiler PATH_TO_C_TEST --runner PATH_TO_AVM2_ZWS_TEST
```

[Shared version table](../../common/as3profile/swf_levels.inc) ·
[Bounds](../src/swf/format_constants.h) · [Matrix](../tests/avm2_container_versions.cpp) ·
[Linker API](../../linker/swl_link_abc_movie_ex.md) ·
[Compiler API](../../disVM/compiler/dvm_compile_as3_project_ex.md).

**0.2773:** [ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) wired into existing 2D API; other R24 APIs remain open.

**0.2774:** [stopAllMovieClips](AVM2_STOP_ALL_MOVIE_CLIPS.md) admitted; accessible subtree, sandbox and shared work budget verified.

**0.2775:** [Stage3D profile matching](AVM2_STAGE3D_PROFILE_MATCHING.md) — BASELINE_EXTENDED admission (FP11.8), actual Context3D.profile and hardware matching (FP12) with asynchronous CPU-provider failure; actual extended/GPU remain open.

**0.2776:** [Buffer usage hint](AVM2_CONTEXT3D_BUFFER_USAGE.md) — FP12/SWF23, STATIC_DRAW/DYNAMIC_DRAW, optional arguments on both factories, native metadata; provider optimization open.

**0.2777:** [RectangleTexture BGRA/NPOT](AVM2_RECTANGLE_TEXTURE.md) — FP11.8/SWF21, one level up to 2048, upload, RTT, clamp/no-mip; extended/packed formats open.

**0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.md) — explicit opt-in, RGBA8 2D/NPOT up to 4096 and 13 mips; no cube/ATF or GPU expansion.

**0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.md) — SWF24/FP13, independent axes for 2D; dynamic setSamplerStateAt and GPU remain open.

**0.2780:** [Native fs state](GRAPHICS_PROGRAM_SAMPLER_STATE.md) — bank, ignoresampler, unified preflight/work; AS3 admission remains open.

**0.2781:** [Guest fs state](AVM2_CONTEXT3D_SET_SAMPLER_STATE.md) — FP11.6/SWF19, three classes, method and AGAL ignoresampler; FP13/SWF24 axes, CPU subset, GPU remains open.

**0.2782:** [Native GameInput](GAME_INPUT_HOST.md) — context-owned registry, copied descriptors, connection tokens, atomic snapshots; AVM2 and OS adapters remain open.

**0.2783:** [AVM2 GameInput polling](AVM2_GAME_INPUT.md) — FP11.8/SWF21, three classes, identity, enabled and samples; events, caching and OS ports remain open.

**0.2784:** [Typed GameInputEvent](AVM2_GAME_INPUT.md) — fourth FP11.8/SWF21 class, device, three constants, clone, explicit AS3 dispatch and GC; automatic host delivery, CHANGE, caching and OS ports remain open.

**0.2785:** [Automatic GameInput lifecycle](AVM2_GAME_INPUT.md) — owner-poll deviceAdded/deviceRemoved, weak sources, stable identity and coalesced snapshots; DEVICE_UNUSABLE, CHANGE, sampleInterval, caching and OS ports remain open.

**0.2786:** [GameInput control CHANGE](AVM2_GAME_INPUT.md) — one event per changed enabled control per tick, including changes returning to the original value; fresh samples deferred, disable resets; DEVICE_UNUSABLE, sampleInterval, caching and OS ports remain open.

**0.2787:** [GameInput usability events](AVM2_GAME_INPUT.md) — explicit native usability state without detach, typed DEVICE_UNUSABLE, stable identity and enable recovery; sampleInterval, caching, full historical event order and OS ports remain open.

**0.2788:** [GameInput sampling](AVM2_GAME_INPUT.md) — enabled sampleInterval int, bounded monotonic raw offers, latest frame sample at zero and rate-limited positive offers, unchanged direct publication; caching and OS ports remain open.

**0.2789:** [GameInput caching](AVM2_GAME_INPUT.md) — start/stop/get, up to 32000 bytes per token, selected IDs, binary64/NaN, endian/append, transactional draining; physical adapters and exact historical comparison remain open.

**0.2790:** [SDL2 GameInput host](GAME_INPUT_SDL.md) — visible standalone player, raw axes/buttons/hats, hotplug, owner sampling and balanced SDL ownership; virtual joystick test, physical devices and other hosts remain open.

**0.2791:** [SDL2 guest integration](GAME_INPUT_SDL.md#end-to-end-guest-check-02791) — lock coherent discovery/sample reads; virtual SDL to real ABC lifecycle, CHANGE, frame/interval sampling, ByteArray cache, GC and reconnect in SWF21/24 and both engines.

**0.2792:** [Unicode password geometry](STANDARD_TEXT.md#password-geometry-and-unicode-02792) — corrected scalar/byte mapping for pointer, caret and selection; native font-backed tests, historical parity open.

**0.2793:** [Adjacent UTF-16 units](STANDARD_TEXT.md#adjacent-utf-16-units-02793) — normalize complete WTF-8 pairs for text, htmlText, replaceText and restrict; canonical limits, NUL and transactional refusal; native and four SWF23/24 engine cases; historical parity open.

**0.2794:** [Masked ranges and underline](TEXT_COLOR_RANGES.md#masked-unicode-ranges-02794) — translate retained logical source spans to display-mask offsets in one scan, without changing text or style; compare detached contours and invalid boundaries.

### Cumulative R25 host regression (0.2794)

Manual strict C90/C++98 GCC build (1085 VM sources, headless/no fonts), with
native x86-64 JIT available. A separately built font-enabled profile uses
the bundled SDK headers, system FreeType/HarfBuzz/FriBidi shared libraries
and source-built libunibreak plus generated original test fonts.

- SWF9–24 independent container/profile/domain matrix: **9216/9216**.
- R24 and earlier guest matrices: **408/408** (GameInput 48, Stage3D profile
  matching 96, RectangleTexture 80, buffer usage 48, sampler state 80,
  per-axis wrap 24, stopAllMovieClips 32); ATF v2 sync/async regression passed.
- Real SDL2 virtual controller guest integration: four SWF21/24
  interpreter/native cases, all passed (in addition to the 48 GameInput cases).
- Eight font-backed executables passed: Unicode password, Unicode surrogate
  pairs, guest surrogate pairs (four SWF23/24 engine cases), scroll, counted
  text, underline transfer, standard field and field editing.

This is a checkpoint towards R25, not G4 release acceptance. Full SWF1–24
catalogue and applications, independent historical reference, compiler/IDE,
foreign platform packages, hardware graphics/physical controller and other
deferred roadmap tasks remain open. No R25 or later stage is marked complete.
