# modelio_ply_decode

[Русский](modelio_ply_decode.ru.md) · [PLY](PLY.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_read.c)

```c
#include <modelio/ply.h>
modelio_ply_status modelio_ply_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_ply_mesh **out);
```

Non-null stable input of accessible length size. The byte cap includes the public mesh and retained arrays, excluding input, fixed scratch and allocator overhead. Vertex UV is stored in each vertex; when MODELIO_PLY_CORNER_UV is present, the cap includes 2*index_count floats in the separate corner_uv array. The cap also includes edge_count*sizeof(modelio_ply_edge) for explicit edges. Edge may precede/follow face; both endpoints must refer to existing vertices, edge color is independent. See [UV profile and ABI](PLY.md#texture-coordinates-and-abi-02745). On success a new owned mesh is returned; release with [modelio_ply_free](modelio_ply_free.md). On failure *out is unchanged. ARGUMENT: missing pointer; MALFORMED: invalid data; LIMIT: cap/size overflow; MEMORY: allocation failure; UNSUPPORTED: excluded schema.

Independent per-face normals/RGBA use MODELIO_PLY_FACE_NORMALS, MODELIO_PLY_FACE_RGB and MODELIO_PLY_FACE_ALPHA. The retained cap includes sizeof(modelio_ply_face) for every face. Rebuild the ABI together.
