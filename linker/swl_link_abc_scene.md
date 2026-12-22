# swl_link_abc_scene

[Русский](swl_link_abc_scene.ru.md) · [Declaration](include/swl.h) · [Implementation](src/scene.c)

Link ABC 46.16 blocks and an authored display list. The result uses SWF 9,
or SWF 10 if the plan includes a [nonzero fill contour](swl_link_scene.md#plan-syntax). Use
`swl_link_abc_scene(plan, size, blocks, count, document_class, compressed,
writer, user, error, capacity)` from `swl.h` with `swl_core`.

| Argument | Meaning |
| --- | --- |
| `plan`, `size` | Readable SWLP1 text and its exact byte count, up to 32 MiB. The plan supplies stage rate, timelines and character IDs. |
| `blocks`, `count` | One or more borrowed ABC blocks in link order with their DoABC names and lazy flags. |
| `document_class` | Optional qualified name bound to character 0. Pass NULL for an entry script. |
| `compressed` | 0 emits FWS. 1 emits CWS. |
| `writer`, `user` | Callback and borrowed context. Copy bytes in the callback to retain them. |
| `error`, `capacity` | Optional diagnostic buffer and its byte capacity. |

Use the [SWLP1 syntax](swl_link_scene.md#plan-syntax) for shapes, bitmaps,
sprites, placements and `L` frame labels. Leading `N frame name` records after
the header declare scene names. Use increasing absolute frame numbers
starting at 1. For example, `N 1 Setup` and `N 2 Result` name the two scenes of
the [fixture plan](../flashVM/tests/fixtures/avm2/project/StatefulDocument.swlp).
Use methods of the document class for frame callbacks. The linker rejects
the AVM1 `A` and `H` records.

After a root-level sprite's closing `E`, add `Y class.name` to bind that
sprite to an AS3 class from the supplied ABC blocks. For example,
`T 7 1 F E Y art.Card` links character 7 to `art.Card` through SymbolClass.
Supply a subclass of MovieClip for a bound sprite. Instances created by
timeline placements then use that class.

The call returns 1 when the writer accepts a complete movie. It returns 0
on invalid input, an allocation or compression error, output larger than
4 MiB decoded, or writer refusal. The callback runs synchronously once upon
successful assembly. SWL owns the temporary movie and opens no files.
Independent calls can use different plans concurrently.

See the [Adobe SWF 9 specification](https://www.mobilefish.com/download/flash/swf_file_format_spec_v9.pdf#page=79)
for the scene-label tag and the [IDE project example](../ide/COMPILER-SERVICE.md#as3-projects)
for pairing a plan with AS3 source.
