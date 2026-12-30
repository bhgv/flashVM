# modelio_gltf_decode_surface

[Русский](modelio_gltf_decode_surface.ru.md) · [glTF overview](GLTF.md) · [Header](../include/modelio/gltf.h) · [Reader](../src/gltf_mesh.c) · [Map resolution](../src/gltf_surface.c)

Use this host call to obtain an indexed triangle mesh together with the material
and embedded image ranges needed for rendering. It parses one trusted GLB 2.0
document and resolves the five core metallic-roughness map references against
that same document. For just the mesh, use
[modelio_gltf_decode_primitive](modelio_gltf_decode_primitive.md).

## Syntax

```c
#include <modelio/gltf.h>

modelio_glb_status modelio_gltf_decode_surface(const void *data, size_t size,
    size_t mesh_index, size_t primitive_index, size_t max_bytes,
    modelio_gltf_surface *out);
```

Link the C99 library `modelio`. The public header supports C90 and C++98.
There are no optional flags or arguments.

| Parameter | Contract |
| --- | --- |
| data, size | Required stable complete GLB and exact byte length. The caller retains the original buffer. |
| mesh_index, primitive_index | Zero-based mesh and primitive within that mesh. For a [scene node](modelio_gltf_decode_scene.md), use its mesh_index and choose a primitive below primitive_count. |
| max_bytes | Peak live heap allocation budget in bytes, including parser bookkeeping and the returned mesh. Zero allows no allocations. Excludes input, output struct, stack and allocator overhead. |
| out | Separate writable caller-owned structure. Release any previous mesh before reusing a successful output. On failure every byte is unchanged. |

## Result and lifetime

On MODELIO_GLB_OK, `out->mesh` owns its vertices and indices. Call
[modelio_gltf_free](modelio_gltf_free.md) once on this mesh. Positions remain
mesh-local. If `mesh->has_material` is set, `mesh->material_index` identifies the
[material](modelio_gltf_decode_material.md) copied into `out->material`.
Otherwise the effective material has the same defaults as an empty glTF
material, including white base color, metallic and roughness factors of one,
opaque alpha and no maps.

| Map in out | Material texture reference |
| --- | --- |
| base_color | base_color_texture |
| metallic_roughness | metallic_roughness_texture |
| normal | normal_texture |
| occlusion | occlusion_texture |
| emissive | emissive_texture |

For each present reference, `map.texture` holds the [sampler and image indices](modelio_gltf_decode_texture.md)
and `map.image` holds an [encoded image view](modelio_gltf_view_image.md).
Views may alias each other. Keep the GLB alive and unchanged until the last
view is consumed. Never free an image pointer. Missing maps have a null
`image.data`, zero size and MODELIO_GLTF_NO_INDEX for the texture, image,
sampler and view references. Ignore the remaining map fields in this case.

The geometry and floating-point requirements of the primitive reader apply.
Each bound texture needs TEXCOORD_0 on the selected primitive and an embedded
image declared as PNG or JPEG. The parser checks core material, sampler, image
and geometry metadata before following links. It resolves image byte ranges
only for the selected material. Pixel validity, complete glTF schema validation,
shading, world transforms and guest admission remain outside this query.

## Failures and concurrency

- MODELIO_GLB_ARGUMENT covers missing required pointers.
- MODELIO_GLB_MALFORMED covers broken framing, invalid mesh or primitive selection,
  inconsistent links or ranges, missing required UVs and duplicate recognized fields.
- MODELIO_GLB_UNSUPPORTED covers unsupported versions, missing BIN, other UV
  sets, textures without a core image source, resource URIs, unsupported MIME
  types, extensions or geometry encodings and incompatible host float formats.
- MODELIO_GLB_LIMIT covers budget, depth, wire or token limits.
- MODELIO_GLB_MEMORY reports an allocation failure.

Work runs synchronously on the caller's thread, without I/O, callbacks or
cancellation. Concurrent readers can share immutable input with separate
outputs. Late map failures release temporary mesh storage before returning.

## Example

```c
modelio_gltf_surface surface;
modelio_glb_status status = modelio_gltf_decode_surface(data, size, 0, 0,
    65536, &surface);
if (status == MODELIO_GLB_OK) {
    if (surface.base_color.image.data) {
        printf("base color bytes=%lu\n", (unsigned long)surface.base_color.image.size);
    }
    modelio_gltf_free(surface.mesh);
}
```

Include stdio.h for printf. The example uses a 64 KiB budget for a small input.
The host releases data after consuming its borrowed views.

[Build and run](../examples/gltf_surface/README.md) · [Regression tests](../tests/gltf_surface_test.c) · [glTF default material](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#default-material)
