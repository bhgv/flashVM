# modelio_gltf_decode_material

[Русский](modelio_gltf_decode_material.ru.md) · [glTF](GLTF.md) · [Header](../include/modelio/gltf.h#L182) · [Implementation](../src/gltf_material.c#L54)

```c
#include <modelio/gltf.h>
modelio_glb_status modelio_gltf_decode_material(const void *data, size_t size,
    size_t material_index, size_t max_bytes, modelio_gltf_material *out);
```

Select an explicit zero-based material from a trusted host GLB 2.0 buffer.
For example, use the material_index of a [mesh](modelio_gltf_decode_primitive.md)
whose has_material flag is set. The result is a plain caller-owned record with
no borrowed pointers or retained parser bytes. If a primitive has no material,
the renderer applies the core defaults; NO_INDEX is not an implicit selector.

| Field | Default | Meaning |
| --- | --- | --- |
| base_color | 1, 1, 1, 1 | Linear RGBA factor in [0,1] |
| metallic, roughness | 1, 1 | Metallic-roughness factors in [0,1] |
| emissive | 0, 0, 0 | Linear RGB factors in [0,1] |
| alpha_mode | OPAQUE | OPAQUE, MASK or BLEND |
| alpha_cutoff | 0.5 | Nonnegative; relevant for MASK only, may exceed 1 |
| double_sided | 0 | Back-face culling flag (1 disables culling) |
| normal_scale | 1 | Finite signed XY normal-map scale |
| occlusion_strength | 1 | Occlusion strength in [0,1] |

Five texture fields hold the original zero-based texture index and TEXCOORD
set (default 0); the absent index is MODELIO_GLTF_NO_INDEX. They are references
only: no URI access, image decoding, sampler acquisition or PBR rendering.

All material records pass preflight, not just the selected one. Recognized
duplicate fields, missing texture index, inappropriate scale/strength fields,
incorrect types, out-of-range indices and non-finite/out-of-range binary32
factors are rejected. Numeric conversion uses the existing locale-independent
decimal routine and float32 rounding. Alpha cutoff requires an explicit mode.
Escaped property names in checked objects and nonempty extension declarations
are declined. Root material/texture/image/sampler arrays and asset are unique;
texture source/sampler fields have checked integer syntax and reference
fixup. This does not certify the full glTF schema or the existence/validity
of resource bytes. The existing general preflight still rejects nonempty
extensions, sparse accessors and morph targets.

max_bytes bounds peak live parser allocations with tracking headers, excluding
stable input, caller storage and allocator overhead. No new fixed cap; the
shared signed integer index/token sizes and decimal limits apply. Output is
unchanged on all errors. OK, ARGUMENT for an absent output or index outside
the array, MALFORMED for invalid GLB or metadata, UNSUPPORTED for unsupported
profile/extensions/escaped names, LIMIT for budget and MEMORY for allocation
failure.

[Core material specification](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#materials) ·
[Example](../examples/gltf_material/README.md) · [Regression](../tests/gltf_material_test.c).

Linux x86-64, CMake 3.10.3: 28 standalone tests passed, including original GLB
material defaults, all five references, exact budget boundary, malformed
unselected records and extraction by a selected triangle's material index.

The two material test/example executables also passed ASan/UBSan with leak checking disabled (executor ptrace). No target GPU, Windows/Android or native STEPcode validation in this C-only build.

[GLB texture and sampler metadata](modelio_gltf_decode_texture.md) — Image and sampler indices, exact filters and U/V wrapping, without resource loading.
