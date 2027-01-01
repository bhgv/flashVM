# modelio_gltf_decode_skin

[Embedded GLB animation](modelio_gltf_decode_motion.md)

[Русский](modelio_gltf_decode_skin.ru.md) · [ModelIO](../README.md) · [modelio_gltf_skin_free](modelio_gltf_skin_free.md)

```c
#include "modelio/gltf_skin.h"
modelio_glb_status modelio_gltf_decode_skin(const void *data, size_t size,
    size_t max_bytes, modelio_gltf_skin **out);
```

Link the C99 modelio library. Pass a complete trusted GLB 2.0 in data with size bytes. max_bytes bounds live parser and result allocations including accounting headers, excluding the input and malloc overhead. Zero admits no allocations. MODELIO_GLB_OK sets *out to a new skin. ARGUMENT, MALFORMED, UNSUPPORTED, LIMIT or MEMORY with the MODELIO_GLB_ prefix leave *out unchanged. The call is synchronous with no I/O or cancellation. Concurrent calls need separate outputs and stable input.

Use one scene with two roots in either order. One has the untransformed mesh and the other begins a parent-first skeleton. The decoder accepts local translations and quaternions, float32 MAT4 inverse bind matrices, one TRIANGLES primitive with POSITION, optional NORMAL and TEXCOORD_0, JOINTS_0 u8/u16 and WEIGHTS_0 float32. Indices are optional. Supply 1–64 joints with distinct nonempty names up to 127 UTF-8 bytes without escapes. Weight sums and squared quaternion norms must be within 0.0001 of unity. The same tolerance applies to each world × inverse identity element. Scale, node matrices and morph targets are unsupported. This call does not extract animation keys.

The result owns vertices, indices, joints and weights. Only image.data points into the input GLB. Keep it alive while using the PNG/JPEG map. The pointer is null when no map exists.

```c
modelio_gltf_skin *rig = NULL;
if (modelio_gltf_decode_skin(bytes, length, budget, &rig) == MODELIO_GLB_OK) {
    printf("%lu\n", (unsigned long)rig->joint_count);
    modelio_gltf_skin_free(rig);
}
```

See the [executable fixture and boundary checks](../tests/gltf_skin_test.c). [C API](../include/modelio/gltf_skin.h) · [C99](../src/gltf_skin.inc)
