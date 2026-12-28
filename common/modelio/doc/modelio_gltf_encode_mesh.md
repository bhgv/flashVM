# modelio_gltf_encode_mesh

[Русский](modelio_gltf_encode_mesh.ru.md) · [glTF](GLTF.md) · [Header](../include/modelio/gltf.h) · [Source](../src/gltf_write.c)

```c
#include <modelio/gltf.h>
modelio_glb_status modelio_gltf_encode_mesh(const modelio_gltf_mesh *mesh,
    size_t max_bytes, void **out, size_t *out_size);
```

Link `modelio` (C99 implementation, C90/C++98 declarations). Produce a self-contained GLB 2.0 with one triangle mesh, one identity node and one default scene. POSITION extrema are formatted as locale-independent decimal min/max. The output vertex data uses tightly packed separate float32 LE accessors; index width is selected from U8/U16/U32 using the largest referenced index, excluding each component type's reserved maximum. Positions, present normal/UV values, original index order and signed zeros in the binary payload are preserved. Missing normal and UV are not serialized. Material references are rejected, rather than replaced with invented materials. Caller supplies unit-length normals if present; exporter checks finiteness but does not validate normal length, topology or geometric degeneracy.

| Parameter | Meaning |
| --- | --- |
| mesh | Required stable readable mesh and arrays, retained by caller. Nonzero vertex and index counts; indices are nonnegative, less than vertex count, count divisible by three. Normal/UV presence flags are 0 or 1. has_material must be 0; material_index ignored in that case. No ownership transfer. |
| max_bytes | Maximum exact output allocation, including headers and JSON/BIN padding. Zero grants no allocation. BIN payload also fits INT_MAX−1 bytes to match the ModelIO metadata reader. Fixed, small stack metadata scratch, not a second model-sized allocation. |
| out, out_size | Required separate outputs. On success owned GLB memory and exact length, no trailing NUL. On failure neither changes. Release with [modelio_glb_free_bytes](modelio_glb_free_bytes.md). |

OK: result ready. ARGUMENT: required pointer missing. MALFORMED: broken mesh arrays/counts/flags, invalid index, nonfinite selected coordinates. LIMIT: arithmetic, reader-compatible BIN/wire cap or caller budget. MEMORY: allocation failed. UNSUPPORTED: material reference, unsupported binary32 layout or unsupported numeric formatting. Internal generated JSON is also checked with the GLB syntax validator. A failed operation does not edit the input.

Synchronous CPU and memory only, independent calls may run concurrently on stable input, no cancellation API and no I/O. Does not read an original GLB, preserve arbitrary extensions or write full scenes, materials, external assets or animation. See [the native export tutorial](../examples/gltf_mesh_export/README.md), [wire regression](../tests/gltf_write_test.c) and [separate upstream validator path](../tests/gltf_validate_test.c).

Related: [modelio_gltf_decode_primitive](modelio_gltf_decode_primitive.md), [modelio_glb_encode](modelio_glb_encode.md).
