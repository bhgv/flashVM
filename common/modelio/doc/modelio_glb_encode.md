# modelio_glb_encode

[Русский](modelio_glb_encode.ru.md) · [GLB](GLB.md) · [Header](../include/modelio/glb.h) · [Source](../src/glb.c)

```c
#include <modelio/glb.h>
modelio_glb_status modelio_glb_encode(const void *json, size_t json_size,
    const void *bin, size_t bin_size, size_t max_bytes, void **out,
    size_t *out_size);
```

- json/json_size: nonnull stable UTF-8 JSON object bytes (without NUL); full syntax validated, no semantic or schema validation.
- bin/bin_size: stable readable bytes. NULL with zero size omits BIN; NULL/nonzero is ARGUMENT; nonnull/zero writes an explicit empty BIN (normally omit).
- max_bytes: caller cap on exact output allocation including headers and padding. No work on payload before wire/size preflight. JSON padded with spaces; BIN with zeros; no appended NUL, no unknown chunks.
- out/out_size: nonnull distinct result variables. On OK, caller owns output, release with modelio_glb_free_bytes. Both unchanged on failure.
- ARGUMENT: invalid pointers; MALFORMED: JSON/Unicode; LIMIT: depth, total wire or max_bytes; MEMORY: allocation failed. Synchronous, thread-safe for independent stable arrays/results; no I/O or global state.

[Example](../examples/glb_roundtrip/README.md) · [Test](../tests/glb_test.c).
