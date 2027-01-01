# modelio_gltf_decode_scene_geometry

The variant `modelio_gltf_decode_scene_colors(data, size, scene_index, max_bytes, &out)` validates scene and materials in one parse. The caller owns `geometry` and `colors` of `modelio_gltf_colored_scene out`. Each `colors[i].rgba` holds four linear floats from draw range i’s baseColorFactor, all one by default. Check `geometry->ranges[i].has_material` to distinguish a missing material. Colors count against max_bytes. Failures leave out unchanged. Release both parts with `modelio_gltf_colored_scene_free(&out)`.

[Русский](modelio_gltf_decode_scene_geometry.ru.md) · [ModelIO](../README.md) · [Scene hierarchy](modelio_gltf_decode_scene.md) · [Instance bake](modelio_gltf_bake_mesh.md)

Assemble a selected **static GLB 2.0 scene** into one independent world-space vertex array and one globally indexed triangle array, ready for a renderer to upload. A range retains the original node, mesh and primitive identities, its vertex and index slices, whether NORMAL and TEXCOORD_0 are present, and the original material reference. Different instances of a shared mesh remain distinct.

```c
#include "modelio/gltf.h"

modelio_glb_status modelio_gltf_decode_scene_geometry(
    const void *data, size_t size, size_t scene_index, size_t max_bytes,
    modelio_gltf_scene_geometry **out);
void modelio_gltf_scene_geometry_free(modelio_gltf_scene_geometry *geometry);
```

Link with the independent C99 `modelio` library. The caller owns stable, trusted GLB bytes for the duration of this synchronous call. The selector is a zero-based scene index, or `MODELIO_GLTF_NO_INDEX` for the explicitly declared default. The API does not open files, resolve URIs or run guest code.

The parser runs once. The existing strict static hierarchy traversal gives parent-before-child breadth-first order. Within each node, primitives appear in source order. The first pass validates accessor spans and charges exact aggregate sizes, the second extracts and bakes each primitive using the existing affine transform. Positions are in world units; normals use the normalized inverse transpose; reflected transforms reverse each triangle winding. Global indices include the vertex offset of the range. Missing normal and UV fields are zero, with the original presence flags retained. Empty scenes succeed with zero counts and NULL arrays.

`max_bytes` bounds peak live allocations: parser including bookkeeping, hierarchy and its traversal scratch, merged result and both temporary meshes (local and baked) for one primitive at a time. Input bytes and allocator overhead are excluded. All temporary allocations are released; success transfers the exact result to the caller, which must call the free function (NULL is allowed). The result survives disposal of the input GLB.

| Status | Meaning |
| --- | --- |
| MODELIO_GLB_OK | Complete independently owned geometry |
| MODELIO_GLB_ARGUMENT | Missing pointer or invalid scene selector |
| MODELIO_GLB_LIMIT | Allocation or parser bound exceeded |
| MODELIO_GLB_MALFORMED | Malformed container, scene, span, geometry or nonfinite value |
| MODELIO_GLB_UNSUPPORTED | Unsupported scene/primitive, projective or singular transform, unsupported host float format |
| MODELIO_GLB_MEMORY | Allocation failure |

Every failure leaves `*out` unchanged, including a failed late primitive. The scene must fit the currently supported static, embedded, triangle-only glTF subset; no skins, animation, morph targets, compressed/sparse attributes or external buffers. Material definitions, texture decoding and the guest viewer bridge remain separate. This does not imply full glTF conformance or permission to expose the parser to untrusted guest data.

[Public declarations](../include/modelio/gltf.h) · [Implementation](../src/gltf_scene_geometry.c) · [Source-built regression](../tests/gltf_bake_test.c). The test covers two references to one mesh with two primitives, mixed attributes, reflection, global indices, empty scene and atomic late refusal. It also searches the exact peak allocation budget and checks the boundary one byte below.
