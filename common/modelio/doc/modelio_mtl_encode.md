# modelio_mtl_encode

[Русский](modelio_mtl_encode.ru.md) · [MTL](MTL.md) · [Header](../include/modelio/mtl.h) · [Source](../src/mtl_write.c)

Serialize an authored or decoded material library to memory without filesystem access. Standalone C99 modelio library; caller owns input and output.

```c
#include <modelio/mtl.h>
modelio_mtl_status modelio_mtl_encode(const modelio_mtl_library *library,
    size_t max_bytes, void **out, size_t *out_size);
```

- library: stable readable materials and text arrays with their counts. Do not mutate during the call. Declaration order, duplicate names and exact name/path bytes are retained. Only fields selected by present are serialized; absent values ignored. Finite numbers within the classic profile are printed with a locale-independent decimal point. Tr normalizes to d, map_bump to bump. Explicit typed map options are serialized before paths; vectors expand to three components. Options without a map reject.
- max_bytes: maximum output allocation in bytes, excluding input and fixed stack. Pass one validates and measures; pass two allocates exactly the measured size and writes. Empty library still emits a 14-byte comment including LF.
- out/out_size: nonnull pointers to separate caller result variables. On OK, receives owned non-NUL-terminated buffer and exact byte count. Release with free(). Both values remain unchanged on every failure. No input ownership transfer, callback or blocking I/O; synchronous and thread-safe for independent stable arrays/results.
- ARGUMENT: null or inconsistent array/count; MALFORMED: out-of-range span, control bytes, #, edge whitespace, trailing backslash, nonfinite/out-of-range value; UNSUPPORTED: unknown flag or map starting with '-'; LIMIT: max_bytes exceeded; MEMORY: allocation failed.
- Maps are not opened, paths not normalized, PBR, unsupported map options and resource resolution not interpreted. Host file writing and its errors remain separate.

[Example](../examples/mtl_lookup/README.md) · [Test](../tests/mtl_write_test.c).
