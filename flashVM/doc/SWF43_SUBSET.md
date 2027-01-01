# SWF43 and Flash Player 32 (R44)

The [native AS3 runner](../../tools/native-as3/run_trace.py) checks the version after it rewrites the stage dimensions and frame rate. Build `flashvm_tests_avm2_timeline` with native tests enabled, then run `ctest -R flashvm_tests_as3_threshold_swf` in the build directory. Each of the 35 tests compiles [ThresholdMovie](../examples/actionscript/bitmap_threshold/ThresholdMovie.as) with and without FIR optimization. The expected trace checks overlap, mask and count. This covers one shared operation across Player versions. AIR uses separate admission rules.

[Русский](SWF43_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF42](SWF42_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2853 — SWF39–43 in the AS3 toolchain and VM

SWF43 is the ceiling of the international Player path. Set `--swf-version 43` in SWL or choose the explicit target in the Dis compiler bridge. Use `fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP32)` before loading. AUTO selects the declaring container level. A smaller host cap applies independently to each movie. No updater or time-based cutoff is installed.

### R40–R48 validation

- R40–R44 use [SWF39](SWF39_SUBSET.md), [SWF40](SWF40_SUBSET.md), [SWF41](SWF41_SUBSET.md), [SWF42](SWF42_SUBSET.md) and SWF43. The [FP20–30 audit](PLAYERGLOBAL_FP20_30.csv) ends at FP30. FP31 and FP32 still require independent SDK identities and member inventories.
- R45 checks SWL 0.3.56 with and without ZWS, 101 and 70 linked movies and 124 sets of three encodings generated through Coco/R, FIR and AS3. Each runs in both modes. The Dis IDE selector is updated in source. The UI still needs execution on target.
- R46 checks 90,650 root/child/profile/engine combinations and 5,256 failed inputs with the original root retained. See `avm2_container_versions.cpp`, `swf_player_boundaries.cpp` and `avm2_file_chooser.cpp` in tests. Targeted ASan/UBSan covers the parser, file host and audio selector. Long-running fuzz and leak checks remain open.
- R47 checks Linux x86-64 interpreter and native JIT, 128 reference device recovery cycles, AGAL2 MRT and half textures on software Mesa, PCM across SWF9–43, worker, camera, microphone and video service regressions. Physical drivers, other CPU ABIs, operating systems, adapters and performance comparisons remain open.
- R48 release sign-off requires the remaining compatibility, documentation, independent fixture and platform evidence. A valid header never guarantees all APIs or opcodes. Keep AIR separate.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP32` | enum constant | [include/flashvm/avm2_api_profile.h:52](../include/flashvm/avm2_api_profile.h#L52) |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:81](../include/flashvm/avm2_api_profile.h#L81) |
<!-- source-links:end -->
