# dvm_compile_as3_project_ex / dvm_compile_as3_project_sources_ex

Call [the capability query](abc_target.c) `dvm_as3_target_available(51, DVM_AS3_AIR_CWS)` first and pass the same pair to either compilation API. Explicit AIR uses the shared FP32 declaration profile with ABC 46.16. Requires SWL 0.3.57. Mixed targets and encodings give DVM_COMPILE_INVALID before dependency lookup. [Tests](test_as3_target.c) compare movies and debug source indices with and without a resolver.

[Русский](dvm_compile_as3_project_ex.ru.md) · [Overview](README.md) · [C API](compiler_engine.h) · [Implementation](abc_project.c) · [Linker](../../linker/swl_link_abc_scene_ex.md)

C99 service 0.1.3 selects the exact output SWF version for the
[existing project](dvm_compile_as3_project.md), including SWLP1,
SWC and resolver-discovered source snapshots. Old APIs and ABI
are unchanged: CWS/SWF9 or SWF10 for W as before.
Calls forward the exact version to the native linker; they do not
rewrite a header after assembly.

| Argument | Meaning |
| --- | --- |
| sources/count, optimize/debug | Same source snapshots, optimizer and debugger index as before. |
| AIR | SWF 44, 50 or 51 · DVM_AS3_AIR_FWS (16), DVM_AS3_AIR_CWS (17) |
| swf_version (Player) | 9 through 43 inclusive. Zero is invalid. |
| encoding (Player) | DVM_AS3_FWS, DVM_AS3_CWS, DVM_AS3_ZWS (SWF13–43 with encoder only). |
| resolve/user | Only for sources_ex: original source provider contract. |
| output | Owns movie and index bytes; release with dvm_compile_dispose. |

```c
if (dvm_as3_target_available(13, DVM_AS3_ZWS))
{
    dvm_compile_as3_project_ex(sources, count, 1, 1, 13,
        DVM_AS3_ZWS, &output);
    /* Check stage and consume bytes. / Проверить stage и использовать байты. */
    dvm_compile_dispose(&output);
}
```

The capability query enters no parser/VM. Invalid target/encoding
returns DVM_COMPILE_INVALID; valid ZWS without SDK returns
DVM_COMPILE_BACKEND, both before dependency lookup. A plan with W under
SWF9 reports located DVM_COMPILE_SOURCE in the .swlp. Failures publish
no partial buffers. Existing Coco/R serialization, budgets and source
snapshots are retained. This selects the container version; it does
**not** enforce the full native member catalogue or all Player changes.
Known class-name gates use the shared AUTO level. The Limbo native entry and
IDE worker accept the extended target range; previous packed request cells
are unchanged. The graphical selector remains separate.
In 0.2758 the C99 service was built with fresh Coco/R grammars and tested with
and without the encoder. 60 source-built SWF13–17 movies (three encodings,
optimized/unoptimized, with/without SWLP1 scene) passed both AVM2 engines
including source-index equality, independent decompression and failed-load
rollback. Full Dis worker execution is still required on the target SDK.

[Runnable project example](examples/as3-target/README.md).

In 0.2764 the same C99 tests passed with and without the encoder, and 96 Coco/R-authored SWF13–20 movies were checked by independent Python zlib/lzma and both AVM2 engines (192 executions). Historical catalogue and full Dis worker acceptance remain open.

In 0.2772 the C99 tests with and without the encoder and 144 Coco/R-authored SWF13–24 movies passed; 288 executions. See [container admission](../../flashVM/doc/SWF24_SUBSET.md). Full Dis worker acceptance remains open.

In 0.2795: 156 Coco/R-authored SWF13–25 movies, 312 executions; see [SWF25](../../flashVM/doc/SWF25_SUBSET.md).
