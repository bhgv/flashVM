# swl_link_swc_project

[Русский](swl_link_swc_project.ru.md) · [Declaration](include/swl_swc.h) · [Implementation](src/swc_link.c)

Include `swl_swc.h` and link `swl_core` with `fvm_zlib`.
`swl_link_swc_project(options, project, compressed, writer, user, error, capacity)`
joins opened Player 9 libraries and authored ABC in one SWF 9 image.
Available in SWL 0.3.23.

| Argument | Meaning |
| --- | --- |
| `options` | Stage width and height of 1–3276 pixels and integer rate of 1–255 fps. NULL selects 550×400 at 12 fps. A scene plan supplies its own parameters. |
| `project` | Required project with at least one authored ABC block and up to 4096 combined blocks. `libraries` holds `library_count` results of [swl_read_swc](swl_read_swc.md) in link order. `document_class` optionally names the root class. `scene` and `scene_size` optionally supply a counted [SWLP1 plan](swl_link_abc_scene.md). |
| `compressed` | 0 emits FWS. 1 emits CWS. |
| `writer`, `user` | Required synchronous callback and its caller state. The callback borrows the final bytes for the call and returns nonzero to accept them. |
| `error`, `capacity` | Optional diagnostic buffer and its capacity in bytes. |

Supported resources include DefineShape through DefineShape4, JPEG2/3,
lossless bitmaps, sprites with supported placement and frame controls, sound
and video records, and scale grids. SWL 0.3.24 adds embedded DefineFont,
DefineFont2/3, font metadata, and text records that refer to these fonts
by character ID. SymbolClass entries may bind sprites and actionless DefineButton2 definitions.
The linker allocates fresh IDs around the authored dictionary and updates
references in shapes, sprites, text and resource records. Lazy library ABC
precedes authored ABC. Class bindings appear between the two groups.
SWL 0.3.25 also relocates bitmap references in DefineMorphShape and
DefineMorphShape2 fills and strokes. Placement ratios and both contours keep
their wire values. SWL 0.3.26 relocates actionless DefineButton2 records
inside linked sprites and preserves their transforms, filters and blend selectors.
SWL 0.3.27 relocates the DefineButtonSound button and sound IDs. Loop and
envelope data keep their wire values. SWL 0.3.28 relocates class bindings for
authored buttons and preserves the resource type for subsequent sound records.
Bitmap class bindings, font classes and active library root
timelines remain outside this profile.

Returns 1 if the callback accepts a complete film. Invalid inputs, an
unsupported or unresolved reference, duplicate class bindings, size
limits and callback failure return 0. The uncompressed output follows the 64 MiB SWL movie
limit. The call borrows inputs and does no filesystem I/O. Independent projects
can link concurrently with independent output callbacks.

The [Dis compiler example](../ide/dis/examples/as3-inheritance/README.md)
builds the libraries from source and calls the API through the compiler service.
See the [C caller](../disVM/compiler/abc_project.c) for the setup and writer.
