# SWF18–20 container and API profile admission (R23)

[Русский](SWF20_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) · [Earlier subset](SWF17_SUBSET.md) · [Profiles](AVM2_API_PROFILE.md)

**Current admission:** since 0.2772 see [SWF21–24](SWF24_SUBSET.md). Bounds and counts below describe the historical series; current tests use SWF25 as the future boundary.

Version 0.2764 extends the verified **container subset**, not the complete
Player API catalogue. The shared table defines the exact effective API
ceiling for each declaring movie:

| SWF | AUTO / maximum | Encodings |
| --- | --- | --- |
| 18 | FP11.5 (1105) | FWS, CWS, ZWS |
| 19 | FP11.6 (1106) | FWS, CWS, ZWS |
| 20 | FP11.7 (1107) | FWS, CWS, ZWS |

The requested C89 profile may lower but never raise the declaring ceiling.
AUTO still means FP10.0 for SWF10. Each independent domain retains its own
version and requested profile; root, loaded and child movies do not promote
one another. The previous ABI, ABC 46.16 verifier, SWF tag subset and budgets
remain intact. SWF21+, later ABC, unsupported tags and new-version AVM1
remain explicitly unsupported. Malformed loads preserve the active root.

SWL 0.3.37 and the C99 Coco/R service author exact SWF9–20 FWS/CWS and
SWF13–20 ZWS (when built with the encoder). No version-byte patch or silent
promotion is used. The C89 ABI, old default SWF9 (SWF10 where winding
requires it) and previous Dis request cells are unchanged. Limbo native
validation and IDE worker target checks are extended to the same range.
The graphical target selector, full Dis runtime execution and historical
Player reference agreement remain open.

## Verification and reproduction

On Linux x86-64, strict C++98 core with actual native JIT and strict C99
linker/compiler:

- 4032 independent-plan combinations: 12 root versions × 12 loaded versions
  × 14 requested profiles × 2 engines, including GC, old name gates, future
  selection rejection and rollback.
- 32 SWL-produced container files (24 without ZWS) executed in both modes.
  Independent zlib/lzma checks compare compressed data with FWS. ABC,
  SWLP1, SWC and reachable dictionary link regressions passed.
- C99 exact target tests pass with and without the LZMA encoder. 96 real
  Coco/R-authored SWF13–20 movies (8 versions × 2 optimizer settings ×
  2 scene modes × 3 encodings), resulting in 192 executions, plus
  failed-load rollback and independent codecs.
- Existing Worker/MessageChannel regression and legacy catalogue comparison
  pass. No device or foreign-platform acceptance claimed.

```sh
python3 flashVM/tests/avm2_container_linker.py PATH_TO_FLASHVM_TEST PATH_TO_SWL
python3 disVM/compiler/tests_as3_target_playback.py --compiler PATH_TO_C_TEST --runner PATH_TO_AVM2_ZWS_TEST
```

[Profile table](../../common/as3profile/swf_levels.inc) · [Bounds](../src/swf/format_constants.h) ·
[Runtime matrix](../tests/avm2_container_versions.cpp) ·
[Linker API](../../linker/swl_link_abc_movie_ex.md) · [C99 compiler](../../disVM/compiler/dvm_compile_as3_project_ex.md).

[Mutex/Condition](AVM2_STANDARD_SYNC.md) are implemented in 0.2765. [Local ByteArray CAS](AVM2_BYTE_ARRAY_ATOMIC.md) is implemented in 0.2766. [Shared store and cross-worker CAS](AVM2_BYTE_ARRAY_SHAREABLE.md) are implemented in 0.2767. [Shared codecs](AVM2_BYTE_ARRAY_SHARED_CODECS.md) implemented in 0.2768. [Native ByteArray consumers](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.md) implemented in 0.2769. [Constrained Stage3D profile](AVM2_CONTEXT3D_PROFILE.md) implemented in 0.2770 as a bounded CPU subset. [Progressive mip residency](AVM2_STAGE3D_STREAMING.md) implemented in 0.2771 (CPU). R23 remains open: exact constrained behavior, extended ATF/graphics, remaining version-specific
API and historical acceptance. [Standard Worker/MessageChannel](AVM2_MESSAGE_CHANNEL.md)
is already available from FP11.4 in the bounded subset.

**0.2781:** [Guest fs state](AVM2_CONTEXT3D_SET_SAMPLER_STATE.md) — FP11.6/SWF19, three classes, method and AGAL ignoresampler; FP13/SWF24 axes, CPU subset, GPU remains open.
