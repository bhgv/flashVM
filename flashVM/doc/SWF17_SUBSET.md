# SWF14–17 container and profile admission (R22/R23)

[Русский](SWF17_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) · [API profiles](AVM2_API_PROFILE.md) · [ZWS](SWF13_ZWS.md)

**Current admission:** since 0.2772 see [SWF21–24](SWF24_SUBSET.md). Bounds and counts below describe the historical series; current tests use SWF25 as the future boundary.

In 0.2754 the verified AVM2 container subset extends to SWF17. This allows
programs targeting 11.1–11.4 to use existing verified functionality without
altering their SWF version. It is not complete Flash Player compatibility.

| SWF | AUTO ceiling | Encodings |
| --- | --- | --- |
| 14 | FP11.1 | FWS/CWS/ZWS |
| 15 | FP11.2 | FWS/CWS/ZWS |
| 16 | FP11.3 | FWS/CWS/ZWS |
| 17 | FP11.4 | FWS/CWS/ZWS |

The explicit native API profile can only lower this ceiling. The declaring
movie keeps its own version and requested profile; loading another movie
cannot promote it. The public C89 API and ABI remain unchanged. The existing
ABC 46.16 verifier and supported SWF tag subset remain in force. SWF18+,
AVM1 in SWF14–17, unsupported tags and unsupported ABC versions are rejected;
malformed data is not accepted. Failure does not replace the active movie.

The standalone [SWL API](../../linker/swl_link_abc_movie_ex.md) 0.3.36 authors
SWF9–17 FWS/CWS; ZWS requires the enabled encoder and SWF13–17.
The older default authoring APIs still output SWF9. Since 0.2758 the C99
[compiler service](../../disVM/compiler/dvm_compile_as3_project_ex.md) emits
exact SWF9–17 from Coco/R AS3 sources; 60 SWF13–17 movies passed both
AVM2 engines. The Dis native entry and IDE target-cell mapping have been
extended, but full Dis worker and graphical target selector acceptance remain.
[COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) is wired in 0.2755; [StageVideo.attachCamera](AVM2_STAGE_VIDEO_ATTACH_CAMERA.md) in 0.2756. [ByteArray LZMA-alone and raw DEFLATE](AVM2_BYTE_ARRAY_COMPRESSION.md) are wired in 0.2760. [Restricted standard Worker lifecycle and primitives](AVM2_STANDARD_WORKERS.md) are wired in 0.2762. [MessageChannel and detached AMF3 transport](AVM2_MESSAGE_CHANNEL.md) are wired in 0.2763. Other new API names, full Worker semantics, newer bytecode/tag coverage and platform
tests remain separate roadmap work.

**0.2764 update:** [SWF18–20](SWF20_SUBSET.md) are now also admitted; the tests at that checkpoint used the SWF21 boundary and the counts below describe the original series.

## Reproduce

Build the player tests and standalone linker using their respective build
instructions. With Python 3, run:

```sh
python3 flashVM/tests/avm2_container_linker.py PATH_TO_FLASHVM_TEST PATH_TO_SWL
```

The runner is `flashvm_tests_avm2_container_versions`. When the linker is
built without ZWS add `--no-zws`. The test generates a small ABC in a
temporary directory, authors 23 SWF files via real CLI commands (18 without
ZWS), checks their headers and executes each initializer in both engines.
The runner without arguments checks 1782 root/detached domain/version/profile
combinations plus rejection and rollback. It requires actual native entries
without fallback when JIT is available.

[Profile map](../../common/as3profile/swf_levels.inc) · [Parser](../src/swf/parser.cpp) ·
[Public profiles](../include/flashvm/avm2_api_profile.h) ·
[Matrix test](../tests/avm2_container_versions.cpp) · [Cross-test](../tests/avm2_container_linker.py).

[Progressive mip residency](AVM2_STAGE3D_STREAMING.md) is wired in 0.2771 for FP11.3/SWF16; hardware acceptance remains open.
