# swl_link_swc_reachable

[Русский](swl_link_swc_reachable.ru.md) · [Declaration](include/swl_swc.h) · [Selection](src/swc_select.c)

Include `swl_swc.h` and link `swl_core` with `fvm_zlib`.
`swl_link_swc_reachable(options, project, compressed, writer, user, error, capacity)`
joins a Player 9 project with the lazy ABC blocks it references.
Available in SWL 0.3.29.

| Argument | Meaning |
| --- | --- |
| `options` | Stage width and height in 1–3276 pixels and integer rate in 1–255 fps. NULL selects 550×400 at 12 fps. A scene plan supplies its own parameters. |
| `project` | Required project with at least one authored ABC block and up to 4096 combined blocks. Libraries come from [swl_read_swc](swl_read_swc.md). `document_class` optionally names the root class. `scene` and `scene_size` optionally supply a counted [SWLP1 plan](swl_link_abc_scene.md). |
| `compressed` | 0 emits FWS. 1 emits CWS. |
| `writer`, `user` | Required synchronous callback and its caller state. The callback borrows the final bytes for the call and returns nonzero to accept them. |
| `error`, `capacity` | Optional diagnostic buffer and its capacity in bytes. |

Fixed package names in the authored ABC and the classes bound by SymbolClass
start the selection. The linker follows matching public declarations across
libraries, including the fixed candidates of namespace sets. Blocks with
nonpublic script traits or without indexed declarations stay in the output.
The output preserves library order and keeps the dictionary records.
Selection uses pool names and may retain a block mentioned by unused code.
The DoABC block is the smallest unit of selection.

Computed ABC names, recognizable reflective operations such as
`getDefinitionByName`, unknown resource bindings, or an incomplete scan
select all library blocks. Use [swl_link_swc_project](swl_link_swc_project.md)
when the caller requires every script, for example to expose a library
catalogue to another program.

Returns 1 if the callback accepts a complete film. Invalid inputs,
unsupported resource relocation, duplicate class bindings, size limits
and callback failure return 0. The uncompressed output limit is 64 MiB.
The call borrows its inputs and works in memory. Independent projects
can link concurrently with independent output callbacks.

The [Dis compiler example](../ide/dis/examples/as3-inheritance/README.md)
builds the libraries from source and calls this function through the
[compiler service](../disVM/compiler/abc_project.c).
