# modelio_gltf_free

[Русский](modelio_gltf_free.ru.md) · [glTF](GLTF.md) · [Header](../include/modelio/gltf.h) · [Source](../src/gltf_mesh.c)

```c
#include <modelio/gltf.h>
void modelio_gltf_free(modelio_gltf_mesh *mesh);
```

Link `modelio`. Release the arrays and mesh returned by [modelio_gltf_decode_primitive](modelio_gltf_decode_primitive.md), once only. NULL is a no-op. No result or error code. All pointers to the mesh and its arrays become invalid; input GLB is independent and not freed. Requires exclusive ownership of the mesh while freeing; no I/O or cancellation. C90/C++98 callable.

[Tutorial](../examples/gltf_primitive/README.md).

The same ownership rule applies to the mesh field returned by [modelio_gltf_decode_surface](modelio_gltf_decode_surface.md). Image views remain valid while the original GLB is alive, independent of the mesh.
