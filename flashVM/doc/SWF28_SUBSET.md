# SWF28 and Flash Player 17 (R29)

[Русский](SWF28_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF27](SWF27_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2838 — SWF28, FP17 and historical SDK comparison

AUTO selects FP17 (1700) for SWF28. An explicit [`FVM_AVM2_API_FP17`](../include/flashvm/avm2_api_profile.h#L37) never
raises the calling movie above its [container ceiling](../../common/as3profile/swf_levels.inc).
ABC 46.16, supported tags, AVM1 policy and budgets are unchanged. SWF29+
and unknown profiles fail without replacing the active plan.
[SWL](../../linker/swl_link_abc_movie_ex.md) and [C99](../../disVM/compiler/dvm_compile_as3_project_ex.md)
produce SWF9–28 FWS/CWS and SWF13–28 ZWS when enabled. The [matrix](../tests/avm2_container_versions.cpp)
exercises 22 profiles × 20 × 20 SWF pairs × two engines. [Linker playback](../tests/avm2_container_linker.py)
runs 56 files with ZWS and 40 without. [Compiler playback](../../disVM/compiler/tests_as3_target_playback.py)
runs 192 actual movies in both engines with independent decompression.

## SDK evidence and open work

[playerglobal.swc](https://github.com/nexussays/playerglobal) ·
[CSV](PLAYERGLOBAL_FP13_20.csv) · [Python](../scripts/check_playerglobal_delta.py) ·
[ABC](../tests/reference/player9_members.cpp)

Supply trusted local SDKs at `13.0/playerglobal.swc` through `20.0/playerglobal.swc`.
The SDK archive is external. Each embedded library is SWF10 regardless of
the target version. The reader decodes ABC declarations without executing
guest code. It omits the compiler-generated RSL Sprite with a varying hash.
The CSV pins SHA-256, definitions, class and instance trait counts, additions,
removals and available scalar literals. Review changes via `--write FILE`.
Signatures, inherited methods, runtime availability and behavior need independent checks.

```sh
cmake -S flashVM -B build -DFVM_BUILD_TESTS=ON -DFVM_PLAYERGLOBAL_ROOT=/path/to/playerglobal
cmake --build build --target flashvm_player9_members
ctest --test-dir build -R '^flashvm_playerglobal_delta$' --output-on-failure
```

FP17 adds six declared members over FP16. `Context3DProfile.STANDARD_EXTENDED`
reads as `standardExtended` for FP17 callers. [The AIR reference](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DProfile.html)
associates this profile with AGAL3 and instancing. FlashVM has no such device.
Direct and hardware matching requests dispatch an asynchronous error without
retiring or relabeling the previous device. Older callers reject the name
synchronously. This is FlashVM provider policy. Historical driver behavior
and the five AVSegmentedSource/AVTimeline additions remain unverified.
[Guest probes](../tests/avm2_stage3d_matching_fp16.inc) cover all three paths.

Keep FP14 anisotropic filtering, FP15 video textures, host zoom events,
backbuffer policy, FP16 caption insets and AV media APIs in the backlog.
The later SDKs provide comparison evidence only. In particular a declaration
on Array alone does not establish typed Vector behavior.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP17` | enum constant | [include/flashvm/avm2_api_profile.h:37](../include/flashvm/avm2_api_profile.h#L37) |
<!-- source-links:end -->
