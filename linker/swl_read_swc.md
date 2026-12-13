# swl_read_swc

[Русский](swl_read_swc.ru.md) · [Declaration](include/swl_swc.h) · [Implementation](src/swc.c)

Include `swl_swc.h` and link `swl_core` with `fvm_zlib`.
`swl_read_swc(data, size, output, error, capacity)` reads a memory snapshot
produced for Player 9. It returns ordered [ABC blocks](include/swl.h) and
public script definitions with counted package and local names. Definitions
mark functions with `Number` parameters and a `Number` result and report
the number of optional parameters and whether there is a rest array.

| Argument | Meaning |
| --- | --- |
| `data`, `size` | Borrowed ZIP bytes up to 64 MiB. The root `library.swf` member may be stored or deflated. |
| `output` | Writable [SwlSwc](include/swl_swc.h). Release any previous result before reusing it. |
| `error`, `capacity` | Optional writable diagnostic buffer and its capacity in bytes. |

Returns 1 on success. A zero result leaves a supplied output empty. ZIP
length, CRC and the FWS or CWS body are checked before reading ABC 46.16
declarations. The reader retains lazy DoABC blocks in movie order. An
isolated root class with `ExcludeClass` metadata and a matching
zero-character SymbolClass mapping belongs to the archive wrapper.
The linked project supplies the timeline and root class. The reader retains
supported dictionary records and reports their presence in `has_resources`.
The [project linker](swl_link_swc_project.md) remaps their references for the
output movie. Unsupported resource records, active root timeline tags and
eager DoABC report a diagnostic.

The archive reader uses the pinned zlib MiniZip sources and works entirely
in memory. Calls with independent outputs can run concurrently. The library
owns the decoded bytes and all views into them until
[swl_dispose_swc](swl_dispose_swc.md). Movie loading performs full ABC
verification. Link opened libraries and the project's entry with
[swl_link_swc_project](swl_link_swc_project.md).
