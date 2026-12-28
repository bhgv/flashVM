# modelio_glb_probe

[Русский](modelio_glb_probe.ru.md) · [GLB](GLB.md) · [Header](../include/modelio/glb.h) · [Source](../src/glb.c)

```c
#include <modelio/glb.h>
modelio_glb_status modelio_glb_probe(const void *data, size_t size,
    modelio_glb_info *out);
```

- data/size: nonnull stable readable complete GLB bytes, exact size, not a prefix. Wire length is uint32. Version 2 only.
- out: nonnull separate result. On success json_offset/json_size name the JSON chunk payload, bin_offset/bin_size the BIN payload including padding, has_bin distinguishes absence from empty BIN, unknown_chunks counts ignored chunk types. Offsets remain valid only while input remains alive and unchanged. No allocation, no ownership transfer, no I/O. Output unchanged on failure.
- ARGUMENT: missing pointer; MALFORMED: bad magic, length/alignment/chunk order, duplicated known chunk or invalid JSON/Unicode; UNSUPPORTED: different GLB version; LIMIT: wire size or JSON depth beyond MODELIO_GLB_JSON_DEPTH (128). No semantic glTF checks.

[Example](../examples/glb_roundtrip/README.md) · [Test](../tests/glb_test.c).
