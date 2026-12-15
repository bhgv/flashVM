# SWF shared libraries

[Русский](SWF_IMPORT_ASSETS.ru.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

`ImportAssets` in SWF 5–7 and `ImportAssets2` in SWF 8 bind exported
characters from another movie to IDs in the importing movie. The importer
copies IDs and retains the exported artwork, timelines and source scope.
An imported sprite plays independently at each placement. For AVM1 movies,
its library initializers run before instance construction. The source root
timeline stays at its initial position.

SWF 9 with AVM2 supports `ImportAssets2` with `ExportAssets` for visual
symbols and embedded faces, including nested re-exports. Each library keeps
its original dictionary and source location. An AVM2 library's ABC is checked and stays
inactive during dictionary import. A dependency containing AVM1 actions in
its root, sprites, placements or buttons is rejected.

`SymbolClass` binds an importer-local sprite, button or embedded font ID
to a class from the importing movie. Timeline placement and `new` use the
class's constructor and the source library's artwork. Imported placements use
positive depths and a sprite placed from an import needs at least one frame.
The import fails before publishing the root when the resolved symbol kind
conflicts with the class.
[SWF 9 tag coverage](AVM2_SWF9_TAGS.md) · [Native fixture](../tests/swf_import_assets.cpp)

## Play a movie with shared assets

Keep the files in the layout used by the SWF. For example, keep
`assets/tiles.swf` under the directory containing `main.swf` if it is the
reference stored in the import tag. Allow one load per file, including the
initial movie.

```sh
flashvm_player --loads 2 --once --mute main.swf
```

With one intermediate library and one artwork library, use `--loads 3`.
The same reference in one importing movie is fetched once. The desktop player
uses the configured file, URL or managed source policy. Missing symbols, a
denied read, or a cyclic dependency fail scene import. Standalone DisVM/Styx
hosts can supply their own reader through the embedding API.

## fvm_swf_set_library_reader

Include [flashvm/swf.h](../include/flashvm/swf.h) and link FlashVM.
Call `fvm_swf_set_library_reader(context, base, reader, userdata)` on the
context owner before importing the root or a child movie. `base` is the
default NUL-terminated source location, copied at registration. Pass an
empty string when the provider has an independent root. `userdata` is
borrowed until replacement or context destruction. Pass a null `reader` to
detach it. Replacing the reader applies to subsequent imports.

The library reader receives the importing file's `base`, the counted-in-SWF
reference as a NUL-terminated `reference`, a zero-initialized
[`FVM_SWFLibrarySource`](../include/flashvm/swf.h#L58) for output, and the registered `userdata`. Resolve
permissions and the path or URL in the host. Return [`FVM_OK`](../include/flashvm/flashvm.h#L44) with `bytes`,
`size`, and a canonical, nonempty `location` valid through the optional
`release(release_userdata)` call. The importer calls `release` once on the
VM owner if the provider sets it, including on failure. Memory-backed callers
can borrow a buffer through the duration of the import.

Registration returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid context or location
and for reentry during import. Allocation failure returns [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46).
Reader errors propagate to the scene importer. The reader runs synchronously.
It must return bytes to the importer before the calling load can complete.
The importer limits recursion to 32 active sources and checks the total decoded
size against the context's SWF limit. Callbacks run without executing the
referenced movie's main timeline.

The fixture [swf_import_assets.cpp](../tests/swf_import_assets.cpp) shows a
memory-backed reader for two independent placements, nested re-exports,
release on error, and cycle rejection. It compares pixels and original source
identity in AVM2 and checks that only the importer executes its ABC. The desktop regression
[import_assets.py](../frontend/tests/import_assets.py) loads a CWS library
from disk and runs its sprite script in the interpreter and automatic JIT.
External sound namespaces and complete Flash Player sandbox parity remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_swf_set_library_reader` | function | [include/flashvm/swf.h:80](../include/flashvm/swf.h#L80) |
| `FVM_SWFLibrarySource` | struct | [include/flashvm/swf.h:58](../include/flashvm/swf.h#L58) |
<!-- source-links:end -->
