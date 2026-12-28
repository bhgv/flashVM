/* Copyright (c) 2026 bhgv
 * EN/RU: Canonical GLB triangle writer and round-trip regression /
 * Запись канонических треугольников GLB и обратное чтение.
 */
#include "modelio/gltf.h"
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "glTF writer:%d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* EN/RU: Read known independent wire word / Прочитать исходное слово LE.
 * bin: bytes / байты; width: 1,2,4 / ширина.
 */
static uint32_t wire_word(const unsigned char *bin, size_t width)
{
    size_t i;
    uint32_t result = 0;
    for (i = 0; i < width; ++i) {
        result |= (uint32_t)bin[i] << (8 * i);
    }
    return result;
}


/* EN/RU: Confirm unchanged outputs on expected failure / Проверить атомарный
 * отказ. mesh: input / вход; cap: limit / лимит; expected: status / код.
 */
static void reject(const modelio_gltf_mesh *mesh, size_t cap, modelio_glb_status expected)
{
    unsigned char marker;
    void *out = &marker;
    size_t size = 123;
    CHECK(modelio_gltf_encode_mesh(mesh, cap, &out, &size) == expected);
    CHECK(out == &marker && size == 123);
}


/* EN/RU: Compare exact vertex fields selected by flags / Сравнить точные
 * поля вершины по флагам. src,decoded: mesh arrays / исходная и прочитанная сетка.
 */
static void compare(const modelio_gltf_mesh *src, const modelio_gltf_mesh *decoded)
{
    size_t i;
    CHECK(src->vertex_count == decoded->vertex_count);
    CHECK(src->index_count == decoded->index_count);
    CHECK(src->has_normals == decoded->has_normals && src->has_texcoords == decoded->has_texcoords);
    CHECK(!decoded->has_material);
    CHECK(!memcmp(src->indices, decoded->indices, src->index_count * sizeof(size_t)));
    for (i = 0; i < src->vertex_count; ++i) {
        CHECK(!memcmp(src->vertices[i].position, decoded->vertices[i].position, 12));
        if (src->has_normals) {
            CHECK(!memcmp(src->vertices[i].normal, decoded->vertices[i].normal, 12));
        } else {
            CHECK(decoded->vertices[i].normal[0] == 0 && decoded->vertices[i].normal[2] == 0);
        }
        if (src->has_texcoords) {
            CHECK(!memcmp(src->vertices[i].texcoord, decoded->vertices[i].texcoord, 8));
        } else {
            CHECK(decoded->vertices[i].texcoord[0] == 0 && decoded->vertices[i].texcoord[1] == 0);
        }
    }
}


/* EN/RU: Verify primitive and optional attribute combinations / Проверить
 * примитив и комбинации атрибутов. No parameters / Без параметров.
 */
static void attributes(void)
{
    modelio_gltf_vertex v[3] = {
        {{-2.f, -0.f, 0.f}, {0.f, 0.f, 1.f}, {0.f, 0.f}},
        {{3.f, 1.f, -4.f}, {0.f, 0.f, 1.f}, {1.f, 0.f}},
        {{1.f, 4.f, 2.f}, {0.f, 0.f, 1.f}, {0.f, 1.f}}
    };
    size_t ix[3] = {2,0,1};
    modelio_gltf_mesh m = {v,ix,3,3,0,0,0,0};
    unsigned opt;
    for (opt = 0; opt < 4; ++opt) {
        void *bytes, *other;
        size_t size, other_size, bin_len;
        char json[2048];
        modelio_glb_info info;
        modelio_gltf_mesh *decoded = NULL;
        const unsigned char *bin;
        m.has_normals = opt & 1u;
        m.has_texcoords = (opt >> 1) & 1u;
        CHECK(modelio_gltf_encode_mesh(&m, 65536, &bytes, &size) == MODELIO_GLB_OK);
        CHECK(modelio_glb_probe(bytes, size, &info) == MODELIO_GLB_OK);
        CHECK(info.has_bin && info.unknown_chunks == 0 && info.json_size < sizeof(json));
        CHECK(wire_word((const unsigned char *)bytes + 8, 4) == size);
        CHECK(wire_word((const unsigned char *)bytes + 12, 4) == info.json_size);
        memcpy(json, (const unsigned char *)bytes + info.json_offset, info.json_size);
        json[info.json_size] = 0;
        CHECK(strstr(json, "\"min\":[-2.000000000e+00,-0.000000000e+00,-4.000000000e+00]") != NULL);
        CHECK(strstr(json, "\"max\":[3.000000000e+00,4.000000000e+00,2.000000000e+00]") != NULL);
        CHECK(strstr(json, "\"scene\":0") != NULL);
        CHECK(strstr(json, "\"componentType\":5121") != NULL);
        bin_len = 36 + (m.has_normals ? 36 : 0) + (m.has_texcoords ? 24 : 0);
        CHECK(info.bin_size == bin_len + 4);
        bin = (const unsigned char *)bytes + info.bin_offset;
        CHECK(wire_word(bin, 4) == UINT32_C(0xc0000000));
        CHECK(wire_word(bin + 4, 4) == UINT32_C(0x80000000));
        CHECK(wire_word(bin + 16, 4) == UINT32_C(0x3f800000));
        CHECK(bin[bin_len] == 2 && bin[bin_len + 1] == 0 &&
              bin[bin_len + 2] == 1 && bin[bin_len + 3] == 0);
        CHECK(modelio_gltf_decode_primitive(bytes, size, 0, 0, 65536, &decoded) == MODELIO_GLB_OK);
        compare(&m, decoded);
        modelio_gltf_free(decoded);
        CHECK(modelio_gltf_encode_mesh(&m, size, &other, &other_size) == MODELIO_GLB_OK);
        CHECK(other_size == size && !memcmp(other, bytes, size));
        modelio_glb_free_bytes(other);
        reject(&m, size - 1, MODELIO_GLB_LIMIT);
        modelio_glb_free_bytes(bytes);
    }
    /* Reject references that cannot be represented, never silently drop. */
    m.has_material = 1;
    reject(&m, 65536, MODELIO_GLB_UNSUPPORTED);
    m.has_material = 0;
    m.has_normals = 2;
    reject(&m, 65536, MODELIO_GLB_MALFORMED);
    m.has_normals = 1;
    ix[0] = 3;
    reject(&m, 65536, MODELIO_GLB_MALFORMED);
    ix[0] = 2;
    m.index_count = 2;
    reject(&m, 65536, MODELIO_GLB_MALFORMED);
    m.index_count = 3;
    m.vertices = NULL;
    reject(&m, 65536, MODELIO_GLB_MALFORMED);
    m.vertices = v;
    v[1].position[0] = INFINITY;
    reject(&m, 65536, MODELIO_GLB_MALFORMED);
    v[1].position[0] = 1;
    v[0].normal[1] = NAN;
    reject(&m, 65536, MODELIO_GLB_MALFORMED);
    m.has_normals = 0;
    v[0].texcoord[0] = INFINITY;
    reject(&m, 65536, MODELIO_GLB_MALFORMED);
    m.has_texcoords = 0;
    reject(&m, 0, MODELIO_GLB_LIMIT);
    m.vertex_count = (size_t)INT_MAX;
    reject(&m, SIZE_MAX, MODELIO_GLB_LIMIT);
}


/* EN/RU: Check reserved-index transitions at 255 and 65535 / Проверить
 * переходы зарезервированных индексов 255 и 65535. last: max index / индекс;
 * width: expected wire bytes / ширина.
 */
static void width_boundary(size_t last, size_t width)
{
    modelio_gltf_vertex *v;
    size_t ix[3] = {0, 1, last}, size, off;
    modelio_gltf_mesh m, *decoded = NULL;
    void *bytes;
    modelio_glb_info info;
    const unsigned char *bin;
    v = (modelio_gltf_vertex *)calloc(last + 1, sizeof(*v));
    CHECK(v != NULL);
    memset(&m, 0, sizeof(m));
    m.vertices = v;
    m.indices = ix;
    m.vertex_count = last + 1;
    m.index_count = 3;
    v[last].position[0] = FLT_MAX;
    v[0].position[1] = -FLT_MAX;
    v[1].position[2] = FLT_MIN;
    CHECK(modelio_gltf_encode_mesh(&m, 4u * 1024u * 1024u, &bytes, &size) == MODELIO_GLB_OK);
    CHECK(modelio_glb_probe(bytes, size, &info) == MODELIO_GLB_OK);
    off = m.vertex_count * 12;
    bin = (const unsigned char *)bytes + info.bin_offset;
    CHECK(wire_word(bin + off, width) == 0);
    CHECK(wire_word(bin + off + width, width) == 1);
    CHECK(wire_word(bin + off + width * 2, width) == last);
    CHECK(info.bin_size == ((off + 3 * width + 3) & ~(size_t)3));
    CHECK(modelio_gltf_decode_primitive(bytes, size, 0, 0, 4u * 1024u * 1024u, &decoded) == MODELIO_GLB_OK);
    compare(&m, decoded);
    modelio_gltf_free(decoded);
    modelio_glb_free_bytes(bytes);
    free(v);
}


/* EN/RU: Execute regression / Запустить регрессию. No parameters / Без параметров. */
int main(void)
{
    attributes();
    width_boundary(254, 1);
    width_boundary(255, 2);
    width_boundary(65534, 2);
    width_boundary(65535, 4);
    reject(NULL, 65536, MODELIO_GLB_ARGUMENT);
    puts("glTF writer exact cap, independent LE, width transitions and roundtrip PASS");
    return 0;
}
