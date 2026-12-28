/* Copyright (c) 2026 bhgv
 * EN/RU: Embedded primitive, checked bounds and budget regression /
 * Встроенный примитив, диапазоны и бюджет.
 */
#include "modelio/gltf.h"
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "glTF:%d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* EN/RU: Author little-endian fixture bytes / Задать исходные байты LE.
 * dst: destination / выход; bits: integer bits / биты; width: bytes / байты.
 */
static void put(unsigned char *dst, uint32_t bits, size_t width)
{
    size_t i;
    for (i = 0; i < width; ++i) {
        dst[i] = (unsigned char)(bits >> (i * 8));
    }
}

static const char minimal[] =
    "{\"asset\":{\"version\":\"2.0\"},"
    "\"buffers\":[{\"byteLength\":36}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"}],"
    "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}]}";

/* EN/RU: Decode through public GLB writer / Декодировать через writer GLB.
 * json,bin,n: original input / исходный вход; limit: budget / бюджет;
 * mesh,prim: selectors / индексы; out: result / результат.
 */
static modelio_glb_status decode(const char *json, const unsigned char *bin,
    size_t n, size_t limit, size_t mesh, size_t prim, modelio_gltf_mesh **out)
{
    void *bytes;
    size_t size;
    modelio_glb_status status;
    CHECK(modelio_glb_encode(json, strlen(json), bin, n, 65536, &bytes, &size) == MODELIO_GLB_OK);
    status = modelio_gltf_decode_primitive(bytes, size, mesh, prim, limit, out);
    modelio_glb_free_bytes(bytes);
    return status;
}

/* EN/RU: Check failure-atomic output / Проверить неизменный выход при ошибке.
 * json,bin,n: fixture / данные; expected: specific status / ожидаемый статус.
 */
static void rejected(const char *json, const unsigned char *bin, size_t n,
    modelio_glb_status expected)
{
    modelio_gltf_mesh sentinel;
    modelio_gltf_mesh *out = &sentinel;
    modelio_glb_status status = decode(json, bin, n, 65536, 0, 0, &out);
    if (status != expected) {
        fprintf(stderr, "expected %d, got %d: %s\n", expected, status, json);
        exit(EXIT_FAILURE);
    }
    CHECK(out == &sentinel);
}

/* EN/RU: Replace one fixture string / Заменить одну строку теста.
 * dst,cap: destination / выход; src,old,replacement: source and substitution /
 * источник и замена.
 */
static void replace(char *dst, size_t cap, const char *src, const char *old,
    const char *replacement)
{
    const char *at = strstr(src, old);
    int written;
    CHECK(at != NULL);
    written = snprintf(dst, cap, "%.*s%s%s", (int)(at - src), src,
        replacement, at + strlen(old));
    CHECK(written >= 0 && (size_t)written < cap);
}

/* EN/RU: Verify index width, interleaved attributes and material index /
 * Проверить разрядность индексов, чередующиеся атрибуты и индекс материала.
 * width: index-byte width / ширина индекса.
 */
static void interleaved(size_t width)
{
    char json[2048], changed[2048];
    unsigned char bin[124] = {0};
    unsigned comp = width == 1 ? 5121 : (width == 2 ? 5123 : 5125);
    int n;
    size_t i, offset = 4;
    size_t len = 100 + width * 3;
    modelio_gltf_mesh *mesh = NULL;
    n = snprintf(json, sizeof(json),
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":%lu}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":4,\"byteLength\":96,\"byteStride\":32,\"target\":34962},"
        "{\"buffer\":0,\"byteOffset\":100,\"byteLength\":%lu,\"target\":34963}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":0,\"byteOffset\":12,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":0,\"byteOffset\":24,\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"},"
        "{\"bufferView\":1,\"componentType\":%u,\"count\":3,\"type\":\"SCALAR\"}],"
        "\"materials\":[{}],\"meshes\":[{\"primitives\":["
        "{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"TEXCOORD_0\":2},\"indices\":3,\"material\":0}]}],"
        "\"nodes\":[{\"mesh\":0,\"translation\":[7,8,9]}],\"scenes\":[{\"nodes\":[0]}],\"scene\":0}",
        (unsigned long)len, (unsigned long)(width * 3), comp);
    CHECK(n > 0 && (size_t)n < sizeof(json));
    put(bin + offset + 4, UINT32_C(0x80000000), 4);
    put(bin + offset + 32, UINT32_C(0x3f800000), 4);
    put(bin + offset + 64 + 4, UINT32_C(0x40000000), 4);
    for (i = 0; i < 3; ++i) {
        put(bin + offset + i * 32 + 20, UINT32_C(0x3f800000), 4);
        put(bin + offset + i * 32 + 24, UINT32_C(0x3f000000), 4);
    }
    put(bin + 100, 2, width);
    put(bin + 100 + width, 0, width);
    put(bin + 100 + width * 2, 1, width);
    CHECK(decode(json, bin, len, 65536, 0, 0, &mesh) == MODELIO_GLB_OK);
    CHECK(mesh && mesh->vertex_count == 3 && mesh->index_count == 3);
    CHECK(mesh->has_normals && mesh->has_texcoords && mesh->has_material && mesh->material_index == 0);
    CHECK(mesh->vertices[1].position[0] == 1 && mesh->vertices[2].position[1] == 2);
    CHECK(mesh->vertices[0].position[0] == 0 && signbit(mesh->vertices[0].position[1]));
    for (i = 0; i < 3; ++i) {
        CHECK(mesh->vertices[i].normal[2] == 1 && mesh->vertices[i].texcoord[0] == 0.5f);
        CHECK(mesh->vertices[i].normal[0] == 0 && mesh->vertices[i].texcoord[1] == 0);
    }
    CHECK(mesh->indices[0] == 2 && mesh->indices[1] == 0 && mesh->indices[2] == 1);
    modelio_gltf_free(mesh);
    put(bin + 100, 3, width);
    rejected(json, bin, len, MODELIO_GLB_MALFORMED);
    put(bin + 100, UINT32_MAX, width);
    rejected(json, bin, len, MODELIO_GLB_MALFORMED);
    put(bin + 100, 2, width);
    replace(changed, sizeof(changed), json, "\"byteStride\":32", "\"byteStride\":30");
    rejected(changed, bin, len, MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), json, "\"byteStride\":32", "\"byteStride\":256");
    rejected(changed, bin, len, MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), json, "\"byteOffset\":24", "\"byteOffset\":28");
    rejected(changed, bin, len, MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), json, "\"byteOffset\":100", "\"byteOffset\":101");
    rejected(changed, bin, len, MODELIO_GLB_MALFORMED);
    put(bin + offset + 20, UINT32_C(0x7f800000), 4);
    rejected(json, bin, len, MODELIO_GLB_MALFORMED);
    put(bin + offset + 20, UINT32_C(0x3f800000), 4);
    put(bin + offset + 24, UINT32_C(0x7f800000), 4);
    rejected(json, bin, len, MODELIO_GLB_MALFORMED);
    put(bin + offset + 24, UINT32_C(0x3f000000), 4);
    replace(changed, sizeof(changed), json, "\"TEXCOORD_0\":2", "\"TEXCOORD_1\":2");
    rejected(changed, bin, len, MODELIO_GLB_UNSUPPORTED);
}

/* EN/RU: Sweep allocation caps, verify exact minimum / Проверить диапазон
 * бюджетов и точный минимум. bin: 36-byte fixture / тестовые 36 байтов.
 */
static void budgets(const unsigned char *bin)
{
    modelio_gltf_mesh sentinel, *out = &sentinel;
    size_t cap, lo = 0, hi = 65536;
    modelio_glb_status status;
    for (cap = 0; cap < hi; cap += 17) {
        status = decode(minimal, bin, 36, cap, 0, 0, &out);
        if (status == MODELIO_GLB_OK) {
            modelio_gltf_free(out);
            hi = cap;
            break;
        }
        CHECK(status == MODELIO_GLB_LIMIT && out == &sentinel);
        lo = cap;
    }
    CHECK(hi < 65536);
    while (hi - lo > 1) {
        cap = lo + (hi - lo) / 2;
        out = &sentinel;
        status = decode(minimal, bin, 36, cap, 0, 0, &out);
        if (status == MODELIO_GLB_OK) {
            modelio_gltf_free(out);
            hi = cap;
        } else {
            CHECK(status == MODELIO_GLB_LIMIT && out == &sentinel);
            lo = cap;
        }
    }
    CHECK(hi == lo + 1);
    printf("glTF exact minimum temporary/owned budget: %lu bytes\n", (unsigned long)hi);
}

/* EN/RU: Execute original and negative fixtures / Выполнить исходные и
 * отрицательные тесты. Return process status / Статус процесса.
 */
int main(void)
{
    unsigned char bin[36] = {0};
    char changed[1024];
    modelio_gltf_mesh sentinel, *mesh = NULL;
    void *bytes;
    size_t size, i;
    modelio_glb_info info;
    put(bin + 12, UINT32_C(0x3f800000), 4);
    put(bin + 28, UINT32_C(0x3f800000), 4);
    CHECK(decode(minimal, bin, sizeof(bin), 65536, 0, 0, &mesh) == MODELIO_GLB_OK);
    CHECK(mesh->vertex_count == 3 && mesh->index_count == 3 && !mesh->has_normals &&
          !mesh->has_texcoords && !mesh->has_material);
    CHECK(mesh->vertices[1].position[0] == 1 && mesh->vertices[2].position[1] == 1);
    for (i = 0; i < 3; ++i) {
        CHECK(mesh->indices[i] == i && mesh->vertices[i].texcoord[0] == 0 &&
            mesh->vertices[i].normal[2] == 0);
    }
    modelio_gltf_free(mesh);
    modelio_gltf_free(NULL);
    budgets(bin);
    interleaved(1);
    interleaved(2);
    interleaved(4);
    put(bin, UINT32_C(0x7f800000), 4);
    rejected(minimal, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    put(bin, UINT32_C(0x7fc00000), 4);
    rejected(minimal, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    put(bin, 0, 4);
    replace(changed, sizeof(changed), minimal, "\"count\":3", "\"count\":0");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"count\":3", "\"count\":2");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"count\":3", "\"count\":2147483648");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"count\":3", "\"count\":3.0");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"count\":3", "\"count\":true");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"count\":3", "\"count\":-3");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"bufferView\":0", "\"bufferView\":0,\"byteOffset\":-1");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"bufferView\":0", "\"bufferView\":0,\"normalized\":true");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_UNSUPPORTED);
    replace(changed, sizeof(changed), minimal, "\"POSITION\":0", "\"POSITION\":0,\"POSITION\":0");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"POSITION\":0", "\"POSITION\":99");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_MALFORMED);
    replace(changed, sizeof(changed), minimal, "\"primitives\":[{", "\"primitives\":[{\"mode\":5,");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_UNSUPPORTED);
    replace(changed, sizeof(changed), minimal, "\"buffers\":[{", "\"buffers\":[{\"uri\":\"/not-opened.bin\",");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_UNSUPPORTED);
    replace(changed, sizeof(changed), minimal, "\"buffers\":", "\"extensionsUsed\":[\"EXT_meshopt_compression\"],\"buffers\":");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_UNSUPPORTED);
    replace(changed, sizeof(changed), minimal, "\"buffers\":", "\"extras\":{\"count\":\"note\"},\"buffers\":");
    CHECK(decode(changed, bin, sizeof(bin), 65536, 0, 0, &mesh) == MODELIO_GLB_OK);
    modelio_gltf_free(mesh);
    replace(changed, sizeof(changed), minimal, "\"version\":\"2.0\"", "\"version\":\"2.1\"");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_UNSUPPORTED);
    replace(changed, sizeof(changed), minimal, "\"count\":3", "\"count\":3,\"sparse\":{}");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_UNSUPPORTED);
    replace(changed, sizeof(changed), minimal, "\"primitives\":[{", "\"primitives\":[{\"targets\":[{}],");
    rejected(changed, bin, sizeof(bin), MODELIO_GLB_UNSUPPORTED);
    rejected(minimal, NULL, 0, MODELIO_GLB_UNSUPPORTED);
    rejected(minimal, bin, sizeof(bin) - 4, MODELIO_GLB_MALFORMED);
    mesh = &sentinel;
    CHECK(decode(minimal, bin, sizeof(bin), 65536, 1, 0, &mesh) == MODELIO_GLB_MALFORMED);
    CHECK(decode(minimal, bin, sizeof(bin), 65536, 0, 1, &mesh) == MODELIO_GLB_MALFORMED);
    CHECK(mesh == &sentinel);
    CHECK(modelio_glb_encode(minimal, strlen(minimal), bin, sizeof(bin), 65536, &bytes, &size) == MODELIO_GLB_OK);
    for (i = 0; i < size; ++i) {
        CHECK(modelio_gltf_decode_primitive(bytes, i, 0, 0, 65536, &mesh) != MODELIO_GLB_OK);
        CHECK(mesh == &sentinel);
    }
    CHECK(modelio_glb_probe(bytes, size, &info) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_primitive(bytes, size, 0, 0, 65536, NULL) == MODELIO_GLB_ARGUMENT);
    modelio_glb_free_bytes(bytes);
    puts("glTF embedded triangle regression PASS");
    return 0;
}
