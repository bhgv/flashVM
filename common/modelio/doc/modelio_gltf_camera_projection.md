# modelio_gltf_camera_projection

[Русский](modelio_gltf_camera_projection.ru.md) · [Header](../include/modelio/gltf.h#L142) · [Implementation](../src/gltf_camera.c#L110) · [Camera decoding](modelio_gltf_decode_camera.md)

```c
modelio_glb_status modelio_gltf_camera_projection(const modelio_gltf_camera *camera,
    float viewport_aspect, float out[16]);
```

Produce a 4×4 column-major right-handed projection with camera forward along negative Z and NDC depth −1 at the near plane, +1 at the far plane (limit at infinity if absent). This follows the OpenGL-style matrices in [glTF 2.0](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#projection-matrices); it is not a GPU upload. Use the viewport ratio only for a perspective camera with no explicit aspect ratio. The projection helper additionally requires a perspective field of view below π; decoding accepts the wider metadata range allowed by the specification. Orthographic negative magnification is preserved. Calculation uses double intermediates and refuses overflow or underflow to zero in nonzero float coefficients.

OK writes the 16 floats. ARGUMENT for invalid camera, output or relevant aspect/FOV, LIMIT for unrepresentable result; no output changes on failure. No allocation, I/O, camera/world view inversion or backend depth remapping. The caller is responsible for those later transform steps.

[Example](../examples/gltf_camera/README.md) · [Regression](../tests/gltf_camera_test.c).
