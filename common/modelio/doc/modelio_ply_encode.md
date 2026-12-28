# modelio_ply_encode

[Русский](modelio_ply_encode.ru.md) · [PLY](PLY.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_write.c)

```c
#include <modelio/ply.h>
modelio_ply_status modelio_ply_encode(const modelio_ply_mesh *mesh,
    modelio_ply_encoding encoding, size_t max_bytes, void **out, size_t *out_size);
```

Stable borrowed mesh and arrays; choose MODELIO_PLY_ASCII, MODELIO_PLY_BINARY_LE or MODELIO_PLY_BINARY_BE. Require contiguous face spans, all corners in range, permitted attributes and finite present coordinates. MODELIO_PLY_UV emits the vertex s/t pair; MODELIO_PLY_CORNER_UV requires a nonempty face list and corner_uv of exactly 2*index_count accessible floats, with each face count <= UINT32_MAX/2. Explicit edges[edge_count] emit after faces, each endpoint a uint32 existing vertex index. Edge RGB/alpha independent of vertex color, EDGE_ALPHA requires EDGE_RGB. max_bytes bounds exact output length with no NUL. Both outputs are unchanged on failure. Release bytes with [modelio_ply_free_bytes](modelio_ply_free_bytes.md). Binary writer requires native IEEE binary32 float layout.

Independent per-face normals/RGBA use MODELIO_PLY_FACE_NORMALS, MODELIO_PLY_FACE_RGB and MODELIO_PLY_FACE_ALPHA. The retained cap includes sizeof(modelio_ply_face) for every face. Rebuild the ABI together.
