# dvm_compile_as3_project_ex / dvm_compile_as3_project_sources_ex

[Русский](dvm_compile_as3_project_ex.ru.md) · [Overview](README.md) · [C API](compiler_engine.h) · [Implementation](abc_project.c) · [Linker](../../linker/swl_link_abc_scene_ex.md)

C99 service 0.1.2 selects the exact output SWF version for the
[existing project](dvm_compile_as3_project.md), including SWLP1,
SWC and resolver-discovered source snapshots. Old APIs and ABI
are unchanged: CWS/SWF9 or SWF10 for W as before.
Calls forward the exact version to the native linker; they do not
rewrite a header after assembly.

| Argument | Meaning |
| --- | --- |
| sources/count, optimize/debug | Same source snapshots, optimizer and debugger index as before. |
| swf_version | 9, 10, 11, 12 or 13. Zero is invalid. |
| encoding | DVM_AS3_FWS, DVM_AS3_CWS, DVM_AS3_ZWS (SWF13 with encoder only). |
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
**not** enforce the native class/member catalogue or all Player changes.
Limbo/IDE continues to use its original profile until the new entry is wired.

[Runnable project example](examples/as3-target/README.md).
