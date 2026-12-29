# modelio_gltf_view_image

[Русский](modelio_gltf_view_image.ru.md) · [glTF](GLTF.md) · [API](../include/modelio/gltf.h) · [Implementation](../src/gltf_image.c)

```c
#include "modelio/gltf.h"

modelio_glb_status modelio_gltf_view_image(const void *data, size_t size,
    size_t image_index, size_t max_bytes, modelio_gltf_image_view *out);
```

Link the C99 ModelIO library. Select an embedded image in a complete trusted GLB 2.0 asset. Pass the texture query's image_index to locate the source of a material texture.

| Parameter | Meaning |
| --- | --- |
| data, size | Stable complete GLB and its byte length. |
| image_index | Zero-based index in images, not textures. |
| max_bytes | Peak parser allocation budget in bytes, excluding the borrowed container. Zero permits no allocation. |
| out | Writable result. data is a read-only pointer into the original GLB, size its exact encoded byte count, buffer_view_index the originating index, type the declared PNG or JPEG format. |

MODELIO_GLB_OK returns the exact slice without copying its payload. The first buffer must reside in the BIN chunk with no URI. Its declared length excludes at most three zero padding bytes. The view must be nonempty, contiguous and entirely inside this declared buffer.

MODELIO_GLB_ARGUMENT covers a missing output or invalid selector. MODELIO_GLB_MALFORMED covers incorrect framing, missing/conflicting image fields, bad indexes, duplicates, malformed sizes and ranges. MODELIO_GLB_UNSUPPORTED covers external/data URIs, other buffers, unsupported MIME or extension metadata. MODELIO_GLB_LIMIT rejects exhausted parser budgets, MODELIO_GLB_MEMORY rejects allocation failures. On any failure out is unchanged.

The type is a declaration, not a validation of PNG/JPEG contents. Feed the bounded byte span to a separate image decoder. The synchronous query never opens files or URLs, resolves URIs, decodes pixels, or allocates GPU resources. It needs no shared mutable state. Keep the GLB alive and unchanged for the lifetime of every borrowed view.

## Example

[Build and run](../examples/gltf_image/README.md) follows texture 0 to its image. The test uses opaque labels instead of binary assets and verifies both MIME types, byte ranges, padding, duplicate keys, URI rejection, budget and failure output.
