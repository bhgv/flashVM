# modelio_gltf_decode_motion

[Русский](modelio_gltf_decode_motion.ru.md)

```c
#include "modelio/gltf_motion.h"
modelio_glb_status modelio_gltf_decode_motion(const void *data, size_t size,
    size_t index, size_t max_bytes, modelio_gltf_motion **out);
```

Link modelio as C99. Supply a complete trusted GLB 2.0 in data with size bytes. index selects a zero-based animation. max_bytes bounds concurrent parser and result allocations excluding input bytes and malloc overhead. Zero admits no allocations. This call is synchronous with no I/O. Concurrent calls require stable input and separate outputs.

Use the [skin](modelio_gltf_decode_skin.md) scene layout and inverse bind matrices. The decoder checks the skeleton and selected tracks without expanding geometry or textures. Supply 1–64 joints and local translation and rotation paths with LINEAR, STEP or CUBICSPLINE float32 samples. Each channel uses a strictly increasing nonnegative time sequence in seconds with min and max. A single LINEAR or STEP sample makes its channel constant. The union of all timestamps including zero must contain 2–256 entries. A later first key holds its value back to zero. A shorter channel holds its last value to the end of the clip.

At added times the decoder interpolates translations linearly and rotations along the shortest quaternion arc, or holds the previous key on a STEP path. For arbitrary playback between two successive poses check step[j] separately for MODELIO_STEP_TRANSLATION and MODELIO_STEP_ROTATION. Hold those components of joint j at the lower key until the upper key is reached. All other paths interpolate normally. XYZW quaternion squared norms allow 0.0001 absolute error. Omitted paths use local bind transforms. Scale and morph targets remain unsupported.

Test the translation and rotation bits of cubic[j] as for step[j]. Each [cubic track](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#interpolation-cubic) needs at least two keys, each with incoming derivative, value and outgoing derivative. Without cubic tracks curves is NULL. Otherwise it uses the poses index. Scale outgoing and next incoming derivatives by the interval in seconds. For rotation multiply each stored quaternion by its own magnitude before Hermite interpolation, preserve the signs and normalize the result. [Segment splitting](../src/gltf_curve.inc) preserves the raw derivative. A zero quaternion at an inserted key fails decoding. Rebuild consumers of the extended structure with the new header.

MODELIO_GLB_OK publishes an independent copy in *out. clip_count counts animations, key_count counts timestamps in seconds. Use poses[t * joint_count + j] for key t and joint j. ARGUMENT, UNSUPPORTED, MALFORMED, LIMIT and MEMORY with the MODELIO_GLB_ prefix leave *out unchanged. Release the result with [modelio_gltf_motion_free](modelio_gltf_motion_free.md).

```c
modelio_gltf_motion *clip = NULL;
if (modelio_gltf_decode_motion(data, size, 0, budget, &clip) == MODELIO_GLB_OK) {
    printf("%lu / %lu\n", (unsigned long)clip->joint_count, (unsigned long)clip->key_count);
    modelio_gltf_motion_free(clip);
}
```

[glTF 2.0](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#animations) · [C99](../tests/gltf_motion_test.inc)
