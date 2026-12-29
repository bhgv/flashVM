# modelio_gltf_decode_camera

[Русский](modelio_gltf_decode_camera.ru.md) · [glTF](GLTF.md) · [Header](../include/modelio/gltf.h#L131) · [Implementation](../src/gltf_camera.c#L65)

```c
#include <modelio/gltf.h>
modelio_glb_status modelio_gltf_decode_camera(const void *data, size_t size,
    size_t camera_index, size_t max_bytes, modelio_gltf_camera *out);
```

Select the zero-based camera index from trusted host GLB 2.0 data in memory, e.g. the `camera_index` of a node returned by [modelio_gltf_decode_scene](modelio_gltf_decode_scene.md). The C99 parser is shared with scene/primitive extraction. No file or URI access; BIN is optional. No dynamic allocation remains after the call. The caller-owned plain record and its values survive input release.

| Field | Perspective | Orthographic |
| --- | --- | --- |
| kind | MODELIO_GLTF_PERSPECTIVE | MODELIO_GLTF_ORTHOGRAPHIC |
| znear | Positive | Nonnegative |
| has_zfar, zfar | Optional; absent means infinite far; otherwise greater than znear | Required, greater than znear |
| has_aspect_ratio, aspect_ratio | Optional positive ratio; otherwise use viewport | No |
| yfov | Positive vertical angle, radians | Unused |
| xmag, ymag | Unused | Nonzero half extents (negative values mirror axes) |

Unused numeric fields are zero. All camera records pass strict raw-key/type/required-field/finite-number preflight, including agreement between declared type and projection object. Duplicate recognized fields and escaped names in those records do not silently override metadata. The selected camera additionally passes the numeric bounds in the table. The usual finite float32 decimal-token and parser allocation limits apply (see [GLTF](GLTF.md)). This is not complete glTF schema validation, camera animation or a resource loader.
`max_bytes` bounds peak live internal parser allocation including tracking headers, excluding stable input, caller storage and allocator overhead. No output write on error.

Status: OK; ARGUMENT for missing output or out-of-range index; MALFORMED for invalid container, required fields, types, numeric bounds or parsing; UNSUPPORTED for unsupported profile/extensions or escaped property name; LIMIT for budget; MEMORY for allocation failure.

Use [modelio_gltf_camera_projection](modelio_gltf_camera_projection.md) to create a matrix.

Specification: [Khronos glTF 2.0 camera and projection requirements](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#cameras).

[Example](../examples/gltf_camera/README.md) · [Regression](../tests/gltf_camera_test.c).

Linux x86-64, CMake 3.10.3: all 26 standalone ModelIO tests passed, including the new camera test and example. ASan/UBSan passed for both with leak checking disabled because LeakSanitizer cannot operate under the executor ptrace. GPU, Windows/Android and STEPcode profile are not tested by this build.
