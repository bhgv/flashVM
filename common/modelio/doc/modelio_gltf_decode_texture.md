# modelio_gltf_decode_texture

[Русский](modelio_gltf_decode_texture.ru.md) · [glTF](GLTF.md) · [API](../include/modelio/gltf.h#L224) · [Code](../src/gltf_texture.c#L25)

```c
#include <modelio/gltf.h>
modelio_glb_status modelio_gltf_decode_texture(const void *data, size_t size,
    size_t texture_index, size_t max_bytes, modelio_gltf_texture *out);
```

Select an explicit zero-based static 2D texture from a trusted host GLB
2.0 buffer. For example, use the index in a [material](modelio_gltf_decode_material.md)
and its corresponding UV set. The result is a plain caller-owned record
without borrowed pointers or retained parser memory. The GLB may be freed
immediately after the call.

| Field | Default | Meaning |
| --- | --- | --- |
| image_index | NO_INDEX | Image (source) index |
| sampler_index | NO_INDEX | Sampler index |
| mag_filter | AUTO (0) | 9728 NEAREST or 9729 LINEAR |
| min_filter | AUTO (0) | 9728/9729 or 9984–9987 (all four mipmap filters) |
| wrap_s, wrap_t | REPEAT (10497) | REPEAT, CLAMP_TO_EDGE (33071), MIRRORED_REPEAT (33648) |

NO_INDEX preserves an absent reference; it is not an implicit texture
selector. AUTO preserves an unspecified filter so that policy remains
with the renderer. If source is absent, application code may supply
a placeholder; the library does not create one. See
[glTF 2.0, §3.8.2 and §5.26](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html).

All actual sampler objects (not extras) undergo unique-field, raw integer
and enum preflight. Source/sampler indices undergo the already shared
integer check and bounded cgltf pointer fixup as for
[material queries](modelio_gltf_decode_material.md). The material API
retains its previous contract. Shared rejection of extensions, sparse
accessors and morph targets is unchanged. Syntax, index, budget or
unsupported-profile errors leave out unchanged. max_bytes bounds peak
parser allocation including tracking headers, excluding stable input and
caller output; no new fixed texture/sampler count cap.

No URI loading, PNG/JPEG validation/decoding, image BIN extraction, UV
transform, GPU upload or rendering. This is not a full glTF schema validator
or a sandbox boundary for untrusted input.

[Example](../examples/gltf_texture/README.md) · [Test](../tests/gltf_texture_test.c).

CMake 3.10.3, Linux x86-64: 30/30 standalone tests/examples; ASan/UBSan passed for the new regression (LeakSanitizer disabled). Exercises every legal filter, default wrapping, invalid enums, duplicate fields, references, exact budget boundary, failure-atomic output and source JSON example.

The target and test also passed with the FlashVM parent CMake build enabling ModelIO and disabling STEPcode.
