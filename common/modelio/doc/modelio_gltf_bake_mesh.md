# modelio_gltf_bake_mesh

[Русский](modelio_gltf_bake_mesh.ru.md) · [ModelIO](../README.md) · [Static scene](modelio_gltf_decode_scene.md) · [Primitive decoder](GLTF.md)

Prepare one static triangle primitive for rendering in the world coordinates of a glTF/GLB instance, independently of FlashVM, OpenGL or any other renderer.

```c
#include "modelio/gltf.h"

modelio_glb_status modelio_gltf_bake_mesh(const modelio_gltf_mesh *source,
    const float matrix[16], size_t max_bytes, modelio_gltf_mesh **out);
```

Link with the C99 `modelio` library. The source must have stable, readable vertex and triangle-index arrays. Pass a finite invertible affine matrix in column-major order, e.g. the `world` matrix of a [scene node](modelio_gltf_decode_scene.md). The bottom row is exactly (0,0,0,1).

- Positions use the affine transformation (including translation), calculated with double intermediates and checked for finite float output.
- Present normals use the inverse transpose of the linear transform and are renormalized. The implementation uses signed cofactor columns, avoiding division by a very small determinant. A zero or nonfinite normal is rejected.
- A negative determinant reverses the second and third indices in each triangle to preserve front-facing orientation when the reflected mesh is baked. Positive determinant preserves index order.
- UVs and the material reference remain unchanged if present. Absent normal, UV and material fields are zeroed. No source array is modified or retained.

`max_bytes` bounds exactly sizeof(modelio_gltf_mesh) plus vertex_count × sizeof(modelio_gltf_vertex) plus index_count × sizeof(size_t). No parser, input bytes or allocator overhead are counted. The output owns all its arrays, and may outlive the source and scene. The caller must free it with [modelio_gltf_free](GLTF.md).

| Status | Meaning |
| --- | --- |
| MODELIO_GLB_OK | New independent output |
| MODELIO_GLB_ARGUMENT | Null required pointer |
| MODELIO_GLB_LIMIT | Output exceeds the allocation budget |
| MODELIO_GLB_MALFORMED | Invalid arrays/counts/flags/index, nonfinite matrix/attribute, zero normal or overflowing position |
| MODELIO_GLB_UNSUPPORTED | Projective or singular affine matrix |
| MODELIO_GLB_MEMORY | Allocation failure |

On refusal `*out` remains unchanged. This is a synchronous trusted-host memory operation; no I/O, guest parsing, shader or GPU calls. Caller remains responsible for all input arrays, cumulative allocation budgets and selecting the matching primitive for each node.

## Example

After decoding the static scene and the matching primitive of one mesh node, pass the node's computed world matrix. Keep separate instances for different nodes sharing a mesh.

```c
modelio_gltf_mesh *world = NULL;
modelio_glb_status status = modelio_gltf_bake_mesh(local,
    scene->nodes[node_index].world, max_bytes, &world);
if (status == MODELIO_GLB_OK) {
    /* Submit world->vertices and world->indices to the renderer. */
    modelio_gltf_free(world);
}
```

The [source-only regression](../tests/gltf_bake_test.c) makes an actual GLB in memory with two references to one mesh. It verifies translation, non-uniform scale, mirror winding, inverse-transpose normals, UVs and material identity; it also checks shear, tiny scales, independent ownership and the exact budget boundary. Run `ctest -R modelio_gltf_bake_test --output-on-failure` in the configured ModelIO build directory.

[Declaration](../include/modelio/gltf.h) · [Implementation](../src/gltf_bake.c). This operation does not yet assemble a whole scene, load textures, skin vertices, evaluate animation or integrate GLB/STEP directly into the SWF viewer.

[Scene assembly](modelio_gltf_decode_scene_geometry.md) applies this transform to all reachable primitives under one peak budget.
