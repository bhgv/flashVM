# modelio_gltf_decode_scene

[Merged scene geometry](modelio_gltf_decode_scene_geometry.md) reuses this traversal to prepare contiguous world-space vertex and index arrays.

Use [modelio_gltf_bake_mesh](modelio_gltf_bake_mesh.md) to transform an independently decoded primitive through a node world matrix.

[Русский](modelio_gltf_decode_scene.ru.md) · [glTF](GLTF.md) · [Header](../include/modelio/gltf.h) · [Implementation](../src/gltf_scene.c)

```c
#include <modelio/gltf.h>
modelio_glb_status modelio_gltf_decode_scene(const void *data, size_t size,
    size_t scene_index, size_t max_bytes, modelio_gltf_scene **out);
```

Link the C99 `modelio` library. The API works with trusted host GLB 2.0 data in memory, including GLB without BIN.

| Parameter | Meaning |
| --- | --- |
| data, size | Stable exact GLB byte span and length. No ownership transfer. |
| scene_index | Zero-based scene index, or `MODELIO_GLTF_NO_INDEX` to select the explicitly declared default. An absent default is an error, not scene 0. |
| max_bytes | Peak live allocation limit in bytes: parser including tracking headers, two size_t scratch arrays of global node count, exact scene descriptor and reachable node array. Excludes input, stack and allocator overhead. |
| out | Required output pointer; assigned an owned metadata object only on success. Its data outlives the source buffer. |

The result's `scene_index` is the resolved selector, `node_count` the number of reachable nodes. `nodes` is stored in breadth-first order, all scene roots first in their declared order and each node's children in their declared order. Each node stores its original `node_index`, parent **output slot** (NO_INDEX for a root), original mesh and camera indices (NO_INDEX when absent), primitive count and two column-major 4×4 float matrices. Local transform is either a provided affine matrix or translation × rotation × scale. World is parent world × local, with double intermediate checked for float overflow. Negative and zero scale are retained. Quaternions must have squared length within 0.0001 of unity, then are normalized for composition. Exact affine last row (0,0,0,1) required; this function does not certify matrix decomposability or apply geometry transforms.

The scene is an inventory of references, not a fully decoded scene: use [modelio_gltf_decode_primitive](modelio_gltf_decode_primitive.md) for a referenced mesh and selected primitive from the same GLB. [Camera parameters](modelio_gltf_decode_camera.md) are available separately. Materials, texture decoding, external buffers, skinning, animations, scene writer, guest API and complete schema validation are not implemented here.

OK means ready. ARGUMENT for missing output or invalid selector/default; MALFORMED for invalid GLB, malformed selected tree/reference, incompatible transforms, duplicate known scene/node keys, invalid numeric token or overflow; LIMIT for parser/walk/result cap; MEMORY for allocation failure; UNSUPPORTED for non-2.0 profile, extensions, skins, animations, morph weights, escaped scene/root/node property names or incompatible float platform. Scene transform numeric tokens use the existing bounded locale-independent decimal parser (up to 80 bytes, absolute exponent at most 400); unrelated metadata is not certified. Parser validates reference fixup globally, selected graph walk checks repeated nodes; unreachable graph topology is not certified. Trusted host data only.

Synchronous; no file/URI access, provider or callbacks. Concurrent calls may use independent outputs and stable shared input; caller excludes destruction during use. Free with [modelio_gltf_scene_free](modelio_gltf_scene_free.md).

[Build/run example](../examples/gltf_scene/README.md) · [Regression](../tests/gltf_scene_test.c).
