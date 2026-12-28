# modelio_ply_decode

[Русский](modelio_ply_decode.ru.md) · [PLY](PLY.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_read.c)

```c
#include <modelio/ply.h>
modelio_ply_status modelio_ply_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_ply_mesh **out);
```

Non-null stable input of accessible length size. The byte cap includes the public mesh and retained arrays, excluding input, fixed scratch and allocator overhead. On success a new owned mesh is returned; release with [modelio_ply_free](modelio_ply_free.md). On failure *out is unchanged. ARGUMENT: missing pointer; MALFORMED: invalid data; LIMIT: cap/size overflow; MEMORY: allocation failure; UNSUPPORTED: excluded schema.
