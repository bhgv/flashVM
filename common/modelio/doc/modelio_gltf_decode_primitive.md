# modelio_gltf_decode_primitive

[Русский](modelio_gltf_decode_primitive.ru.md) · [glTF](GLTF.md) · [Header](../include/modelio/gltf.h) · [Source](../src/gltf_mesh.c)

```c
#include <modelio/gltf.h>
modelio_glb_status modelio_gltf_decode_primitive(const void *data, size_t size,
    size_t mesh_index, size_t primitive_index, size_t max_bytes,
    modelio_gltf_mesh **out);
```

Link the C99 `modelio` library. Public declarations are C90 and C++98 compatible.

| Parameter | Meaning |
| --- | --- |
| data, size | Required stable readable complete GLB byte span and exact length. Caller retains input. |
| mesh_index, primitive_index | Zero-based metadata positions; primitive relative to selected mesh. |
| max_bytes | Required peak live allocation budget in bytes, inclusive of parser headers and result; zero grants no allocations. Excludes input and allocator overhead. |
| out | Required separate output pointer. On success assigned an owned `modelio_gltf_mesh`; its arrays remain valid after freeing input. On failure untouched. |

OK: result ready. ARGUMENT: missing pointer. MALFORMED: invalid GLB/JSON, metadata or selected index/range/value (including out-of-range mesh selection or nonfinite vertex). LIMIT: wire/depth/token budget or allocation cap. MEMORY: allocation failed. UNSUPPORTED: other versions, no BIN, incompatible host float format, unsupported extensions or geometry encodings, selected external data. For admitted features and conservative exclusions see [GLTF](GLTF.md). A successful extraction is not full-asset validation.

Synchronous CPU and memory only; no I/O, global model state or blocking callback, no cancellation API. Concurrent calls may use independent outputs and stable shared input. Trusted host inputs only; no guest admission. Free via [modelio_gltf_free](modelio_gltf_free.md).

[Build/run tutorial](../examples/gltf_primitive/README.md) · [Regression](../tests/gltf_test.c).
