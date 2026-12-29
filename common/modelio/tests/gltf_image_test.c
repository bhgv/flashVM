/* Copyright (c) 2026 bhgv
 * EN: Test borrowed image bounds, MIME, unsupported sources and budgets.
 * RU: Проверить границы, MIME, неподдерживаемые источники и бюджет.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "image:%d: %s\n", __LINE__, #x); exit(1); } } while (0)
#define BUDGET 65536u /* Peak parser bytes for these small fixtures. */
#define ASSET "{\"asset\":{\"version\":\"2.0\"},"
#define BUFFER "\"buffers\":[{\"byteLength\":11}],"
#define VIEWS "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":2,\"byteLength\":4},{\"buffer\":0,\"byteOffset\":6,\"byteLength\":5}],"
#define IMAGE_PNG "{\"bufferView\":0,\"mimeType\":\"image/png\"}"
#define GOOD ASSET BUFFER VIEWS "\"images\":[" IMAGE_PNG ",{\"bufferView\":1,\"mimeType\":\"image/jpeg\"}],\"textures\":[{\"source\":1}]}"

static const unsigned char payload[] = "ABCDEFGHIJK"; /* Opaque test labels, not encoded pictures. */


/* EN: Construct a GLB in memory from metadata and optional opaque bytes.
 * RU: Собрать GLB в памяти из метаданных и необязательных непрозрачных байтов. */
static void fixture(const char *json, const void *bin, size_t length, void **bytes, size_t *size)
{
    CHECK(modelio_glb_encode(json, strlen(json), bin, length, BUDGET, bytes, size) == MODELIO_GLB_OK);
}


/* EN: Failure leaves view untouched. RU: Ошибка оставляет срез неизменным. */
static void rejected(const char *json, const void *bin, size_t length, modelio_glb_status expected)
{
    void *bytes;
    size_t size;
    modelio_gltf_image_view view, before;
    fixture(json, bin, length, &bytes, &size);
    memset(&view, 0x5a, sizeof(view));
    memcpy(&before, &view, sizeof(view));
    CHECK(modelio_gltf_view_image(bytes, size, 0, BUDGET, &view) == expected);
    CHECK(!memcmp(&view, &before, sizeof(view)));
    modelio_glb_free_bytes(bytes);
}


/* EN: Check both borrowed spans, the texture-to-image chain and exact budget boundary.
 * RU: Проверить оба среза, переход от текстуры к изображению и границу бюджета. */
static void valid(void)
{
    void *bytes;
    size_t size, low = 0, high = BUDGET;
    modelio_glb_info info;
    modelio_gltf_image_view view, before;
    modelio_gltf_texture texture;
    fixture(GOOD, payload, sizeof(payload) - 1, &bytes, &size);
    CHECK(modelio_glb_probe(bytes, size, &info) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_view_image(bytes, size, 0, high, &view) == MODELIO_GLB_OK);
    CHECK(view.type == MODELIO_GLTF_IMAGE_PNG && view.size == 4 && view.buffer_view_index == 0);
    CHECK(view.data == (unsigned char *)bytes + info.bin_offset + 2 && !memcmp(view.data, "CDEF", 4));
    CHECK(modelio_gltf_decode_texture(bytes, size, 0, high, &texture) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_view_image(bytes, size, texture.image_index, high, &view) == MODELIO_GLB_OK);
    CHECK(view.type == MODELIO_GLTF_IMAGE_JPEG && view.size == 5 && view.buffer_view_index == 1);
    CHECK(view.data == (unsigned char *)bytes + info.bin_offset + 6 && !memcmp(view.data, "GHIJK", 5));
    memcpy(&before, &view, sizeof(view));
    CHECK(modelio_gltf_view_image(bytes, size, 2, high, &view) == MODELIO_GLB_ARGUMENT);
    CHECK(!memcmp(&view, &before, sizeof(view)));
    CHECK(modelio_gltf_view_image(bytes, size, 0, high, NULL) == MODELIO_GLB_ARGUMENT);
    CHECK(modelio_gltf_view_image(bytes, size - 1, 0, high, &view) != MODELIO_GLB_OK);
    while (high - low > 1) {
        size_t mid = (high + low) / 2;
        modelio_glb_status status = modelio_gltf_view_image(bytes, size, 0, mid, &view);
        if (status == MODELIO_GLB_OK) {
            high = mid;
        } else {
            CHECK(status == MODELIO_GLB_LIMIT);
            low = mid;
        }
    }
    CHECK(modelio_gltf_view_image(bytes, size, 0, high, &view) == MODELIO_GLB_OK);
    memcpy(&before, &view, sizeof(view));
    CHECK(modelio_gltf_view_image(bytes, size, 0, high - 1, &view) == MODELIO_GLB_LIMIT);
    CHECK(!memcmp(&view, &before, sizeof(view)));
    ((unsigned char *)bytes)[info.bin_offset + 11] = 1;
    CHECK(modelio_gltf_view_image(bytes, size, 0, high, &view) == MODELIO_GLB_MALFORMED);
    CHECK(!memcmp(&view, &before, sizeof(view)));
    modelio_glb_free_bytes(bytes);
}


/* EN: Exercise invalid sources and sizes without touching image contents.
 * RU: Проверить неверные источники и размеры без обработки содержимого. */
int main(void)
{
    valid();
    rejected(GOOD, NULL, 0, MODELIO_GLB_MALFORMED);
    rejected(GOOD, payload, 7, MODELIO_GLB_MALFORMED);
    rejected(ASSET "\"images\":[{\"uri\":\"file:///never-open.png\"}]}",
        NULL, 0, MODELIO_GLB_UNSUPPORTED);
    rejected(ASSET "\"images\":[{\"uri\":\"data:image/png;base64,AAAA\"}]}",
        NULL, 0, MODELIO_GLB_UNSUPPORTED);
    rejected(ASSET BUFFER VIEWS "\"images\":[{\"bufferView\":0,\"mimeType\":\"image/webp\"}]}",
        payload, 11, MODELIO_GLB_UNSUPPORTED);
    rejected(ASSET BUFFER VIEWS "\"images\":[{\"bufferView\":0,\"uri\":\"x.png\",\"mimeType\":\"image/png\"}]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER VIEWS "\"images\":[{\"bufferView\":0}]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER VIEWS "\"images\":[{\"bufferView\":99,\"mimeType\":\"image/png\"}]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":10,\"byteLength\":2}],\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER "\"bufferViews\":[{\"buffer\":0,\"byteLength\":4,\"byteLength\":3}],\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER "\"bufferViews\":[{\"byteLength\":4}],\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER VIEWS "\"images\":[{\"bufferView\":0,\"mimeType\":false}]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER VIEWS "\"images\":[{\"bufferView\":0,\"mimeType\":\"image/png\",\"mimeType\":\"image/jpeg\"}]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER VIEWS "\"images\":[" IMAGE_PNG "],\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER "\"bufferViews\":[{\"buffer\":0,\"byteLength\":4,\"byteStride\":4}],\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET "\"buffers\":[{\"byteLength\":11,\"uri\":\"outside.bin\"}]," VIEWS "\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_UNSUPPORTED);
    rejected(ASSET "\"buffers\":[{\"byteLength\":11},{\"byteLength\":4,\"uri\":\"outside.bin\"}],"
        "\"bufferViews\":[{\"buffer\":1,\"byteLength\":4}],\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_UNSUPPORTED);
    rejected(ASSET BUFFER "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":2147483646,\"byteLength\":1}],\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    rejected(ASSET BUFFER "\"bufferViews\":[{\"buffer\":0,\"byteLength\":0}],\"images\":[" IMAGE_PNG "]}",
        payload, 11, MODELIO_GLB_MALFORMED);
    puts("GLB image view PASS");
    return 0;
}
