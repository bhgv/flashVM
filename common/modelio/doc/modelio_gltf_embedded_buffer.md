# modelio_gltf_embedded_buffer

[Русский](modelio_gltf_embedded_buffer.ru.md) · [ModelIO](../README.md) · [GLB encoding](modelio_glb_encode.md)

Locate the single embedded buffer of a JSON glTF document. The paired [3D viewer](../../../ide/tutorials/viewer-3d.md) uses this step to pass JSON and binary models through the same mesh and animation decoders. This function performs no external lookups.

## Syntax

Include [modelio/gltf_embedded.h](../include/modelio/gltf_embedded.h) and link with modelio. Available since FlashVM 0.3120.

~~~c
modelio_glb_status modelio_gltf_embedded_buffer(
    const void *json, size_t size, modelio_gltf_embedded_info *out);
~~~

Pass a stable UTF-8 object and its exact byte size without a trailing NUL. The caller supplies separate writable storage for out. All returned offsets refer to the original input. The scanner owns no memory, retains no pointers, invokes no callback and can run concurrently over immutable input. Work is linear in size and JSON nesting is limited to 128 levels.

## Result and example

~~~c
modelio_gltf_embedded_info info;
modelio_glb_status status = modelio_gltf_embedded_buffer(json, size, &info);
if (status == MODELIO_GLB_OK) {
    const char *base64 = (const char *)json + info.offset;
    size_t encoded = info.length;
    /* Use the counted span, including any Base64 padding. */
}
~~~

On success, concatenate the bytes before first with the bytes starting at after. The resulting JSON has no buffer URI. Decode length bytes at offset as Base64, verify the decoded count against byte_length and pass the two parts to [modelio_glb_encode](modelio_glb_encode.md). The [viewer adapter](../../../flashVM/src/capi/model_preview_gltf.inc) checks space for both intermediate buffers and the encoded container together. A successful scan alone does not validate Base64 or the glTF schema.

Failure preserves out. MODELIO_GLB_ARGUMENT means a missing pointer, MODELIO_GLB_MALFORMED means invalid JSON and MODELIO_GLB_LIMIT signals excessive nesting. MODELIO_GLB_UNSUPPORTED covers missing or duplicate buffers, multiple buffers, a missing or duplicate uri or byteLength, nonpositive or unrepresentable sizes, escaped keys in the root or buffer object and unsupported URIs. The URI must use a literal data:application/octet-stream;base64, or data:application/gltf-buffer;base64, prefix and an unescaped payload. See the [tests](../tests/glb_test.c).
