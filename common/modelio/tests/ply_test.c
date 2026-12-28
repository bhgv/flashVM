/* Copyright (c) 2026 bhgv
 * EN: Independent PLY ASCII/binary endian, attributes, bounds and rollback.
 * RU: Независимые проверки ASCII/binary PLY, атрибутов, лимитов и отката.
 */
#include "modelio/ply.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "PLY:%d: %s\n", __LINE__, #expr); return 0; } } while (0)

/* EN: Reordered fields, concave-independent polygon and exact RGBA values.
 * RU: Переставленные свойства, независимый многоугольник и точные RGBA. */
static const char ascii[] =
    "ply\r\nformat ascii 1.0\ncomment original quadrilateral\n"
    "element vertex 4\nproperty uchar green\nproperty float z\nproperty float nx\n"
    "property float64 x\nproperty uchar alpha\nproperty float ny\nproperty uchar blue\n"
    "property float y\nproperty uchar red\nproperty float nz\n"
    "element face 1\nproperty list uchar int vertex_indices\nend_header\n"
    "20 0 0 0 255 0 30 0 10 1\n"
    "50 0 0 2 128 0 60 0 40 1\n"
    "80 -0.0 0 2 64 0 90 2 70 1\n"
    "110 0 0 0 32 0 120 2 100 1\n"
    "4 0 1 2 3\r\n";


/* EN: Test field-order independence and exact retained budget.
 * RU: Проверить независимость порядка свойств и точный лимит. */
static int ascii_case(void)
{
    const unsigned char expected[][4] = {{10,20,30,255},{40,50,60,128},{70,80,90,64},{100,110,120,32}};
    modelio_ply_mesh *mesh = NULL;
    modelio_ply_mesh *out;
    size_t i;
    size_t bytes;
    CHECK(modelio_ply_decode(ascii, sizeof(ascii) - 1, 8192, &mesh) == MODELIO_PLY_OK);
    CHECK(mesh->vertex_count == 4 && mesh->face_count == 1 && mesh->index_count == 4);
    CHECK(mesh->attributes == (MODELIO_PLY_NORMALS | MODELIO_PLY_RGB | MODELIO_PLY_ALPHA));
    CHECK(mesh->faces[0].first_index == 0 && mesh->faces[0].index_count == 4);
    for (i = 0; i < 4; ++i) {
        const modelio_ply_vertex *v = mesh->vertices + i;
        CHECK(v->position[0] == (i == 1 || i == 2 ? 2 : 0));
        CHECK(v->position[1] == (i >= 2 ? 2 : 0) && v->position[2] == 0.0f);
        CHECK(!!signbit(v->position[2]) == (i == 2));
        CHECK(v->normal[0] == 0 && v->normal[1] == 0 && v->normal[2] == 1);
        CHECK(!memcmp(v->rgba, expected[i], 4) && mesh->indices[i] == i);
    }
    bytes = sizeof(*mesh) + 4 * sizeof(*mesh->vertices) + sizeof(*mesh->faces) + 4 * sizeof(*mesh->indices);
    out = mesh;
    CHECK(modelio_ply_decode(ascii, sizeof(ascii) - 1, bytes - 1, &out) == MODELIO_PLY_LIMIT && out == mesh);
    CHECK(modelio_ply_decode(ascii, sizeof(ascii) - 1, bytes, &out) == MODELIO_PLY_OK && out != mesh);
    modelio_ply_free(out);
    modelio_ply_free(mesh);
    return 1;
}


/* EN: Append literal wire words independently of the parser and host endian.
 * RU: Дописать литеральные слова независимо от декодера и порядка хоста. */
static void wire(unsigned char *dst, size_t *pos, uint64_t value, unsigned bytes, int big)
{
    unsigned i;
    for (i = 0; i < bytes; ++i) {
        const unsigned shift = (big ? bytes - 1u - i : i) * 8u;
        dst[(*pos)++] = (unsigned char)(value >> shift);
    }
}


/* EN: Both binary byte orders: double X, float Y/Z, RGB, ushort list count
 * and uint indices. Reject truncation at all byte boundaries and NaN/Inf.
 * RU: Оба порядка binary: double X, float Y/Z, RGB, ushort count и uint
 * индексы. Отклонить все усечения и NaN/Inf. */
static int binary_case(int big)
{
    const char *format = big ? "binary_big_endian" : "binary_little_endian";
    const uint64_t x[] = {UINT64_C(0), UINT64_C(0x3ff8000000000000), UINT64_C(0xc000000000000000)};
    const uint32_t y[] = {0, 0x3e800000u, 0x40800000u};
    const uint32_t z[] = {0, 0x80000000u, 0x3fc00000u};
    const float expected[][3] = {{0,0,0},{1.5f,.25f,-0.0f},{-2,4,1.5f}};
    unsigned char data[1024];
    unsigned char damaged[1024];
    size_t pos, header, i, j;
    modelio_ply_mesh *mesh = NULL;
    modelio_ply_mesh *out;
    int printed = snprintf((char *)data, sizeof(data),
        "ply\nformat %s 1.0\nelement vertex 3\nproperty double x\n"
        "property float y\nproperty float z\nproperty uchar red\nproperty uchar green\n"
        "property uchar blue\nelement face 1\nproperty list ushort uint vertex_indices\nend_header\n", format);
    CHECK(printed > 0 && (size_t)printed < sizeof(data) - 100u);
    header = pos = (size_t)printed;
    for (i = 0; i < 3; ++i) {
        wire(data, &pos, x[i], 8, big);
        wire(data, &pos, y[i], 4, big);
        wire(data, &pos, z[i], 4, big);
        data[pos++] = (unsigned char)(10u + i);
        data[pos++] = (unsigned char)(20u + i);
        data[pos++] = (unsigned char)(30u + i);
    }
    wire(data, &pos, 3u, 2, big);
    wire(data, &pos, 0u, 4, big);
    wire(data, &pos, 1u, 4, big);
    wire(data, &pos, 2u, 4, big);
    CHECK(modelio_ply_decode(data, pos, 8192, &mesh) == MODELIO_PLY_OK);
    CHECK(mesh->vertex_count == 3 && mesh->face_count == 1 && mesh->index_count == 3);
    CHECK(mesh->attributes == MODELIO_PLY_RGB && mesh->faces[0].index_count == 3);
    for (i = 0; i < 3; ++i) {
        for (j = 0; j < 3; ++j) {
            CHECK(mesh->vertices[i].position[j] == expected[i][j] &&
                !!signbit(mesh->vertices[i].position[j]) == !!signbit(expected[i][j]));
            CHECK(mesh->vertices[i].normal[j] == 0);
        }
        CHECK(mesh->vertices[i].rgba[0] == 10u+i && mesh->vertices[i].rgba[1] == 20u+i &&
            mesh->vertices[i].rgba[2] == 30u+i && mesh->vertices[i].rgba[3] == 255);
        CHECK(mesh->indices[i] == i);
    }
    out = mesh;
    for (i = 0; i < pos; ++i) {
        CHECK(modelio_ply_decode(data, i, 8192, &out) != MODELIO_PLY_OK && out == mesh);
    }
    memcpy(damaged, data, pos);
    i = header;
    wire(damaged, &i, UINT64_C(0x7ff0000000000000), 8, big);
    CHECK(modelio_ply_decode(damaged, pos, 8192, &out) == MODELIO_PLY_MALFORMED && out == mesh);
    i = header;
    wire(damaged, &i, UINT64_C(0x7ff8000000000000), 8, big);
    CHECK(modelio_ply_decode(damaged, pos, 8192, &out) == MODELIO_PLY_MALFORMED && out == mesh);
    i = header;
    wire(damaged, &i, UINT64_C(0x7fefffffffffffff), 8, big);
    CHECK(modelio_ply_decode(damaged, pos, 8192, &out) == MODELIO_PLY_MALFORMED && out == mesh);
    memcpy(damaged, data, pos);
    i = pos - 4;
    wire(damaged, &i, 3u, 4, big);
    CHECK(modelio_ply_decode(damaged, pos, 8192, &out) == MODELIO_PLY_MALFORMED && out == mesh);
    data[pos] = 0;
    CHECK(modelio_ply_decode(data, pos + 1, 8192, &out) == MODELIO_PLY_MALFORMED && out == mesh);
    modelio_ply_free(mesh);
    return 1;
}


#define BASE "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\nproperty float y\nproperty float z\n"
#define POINT BASE "end_header\n"
#define FACE BASE "element face 1\nproperty list char int vertex_indices\nend_header\n0 0 0\n"

/* EN: Unsupported schemas, exact body sizes, malformed ranges and point cloud.
 * RU: Неподдержанные схемы, размер тела, неверные диапазоны и облако точек. */
static int errors(void)
{
    static const struct {
        const char *data; /* Source fixture / Исходник. */
        modelio_ply_status status; /* Contract result / Эталонный результат. */
    } cases[] = {
        {POINT "0 0 0 1", MODELIO_PLY_MALFORMED},
        {POINT "0 0 nan", MODELIO_PLY_MALFORMED},
        {POINT "0 0 1e99", MODELIO_PLY_MALFORMED},
        {POINT "0 0", MODELIO_PLY_MALFORMED},
        {BASE "property float x\nend_header\n", MODELIO_PLY_MALFORMED},
        {BASE "property float nx\nend_header\n", MODELIO_PLY_UNSUPPORTED},
        {BASE "property uchar alpha\nend_header\n", MODELIO_PLY_UNSUPPORTED},
        {BASE "property float confidence\nend_header\n", MODELIO_PLY_UNSUPPORTED},
        {BASE "element edge 0\nend_header\n", MODELIO_PLY_UNSUPPORTED},
        {BASE "element face 0\nend_header\n", MODELIO_PLY_MALFORMED},
        {FACE "-1", MODELIO_PLY_MALFORMED},
        {FACE "2 0 0", MODELIO_PLY_MALFORMED},
        {FACE "3 0 0 -1", MODELIO_PLY_MALFORMED},
        {FACE "3 0 0 1", MODELIO_PLY_MALFORMED},
        {FACE "128 0 0 0", MODELIO_PLY_MALFORMED},
        {BASE "property uchar red\nproperty uchar green\nproperty uchar blue\nend_header\n0 0 0 256 0 0", MODELIO_PLY_MALFORMED},
        {"ply\nformat ascii 2.0\n", MODELIO_PLY_UNSUPPORTED},
        {"ply\nformat ascii 1.0\nelement vertex 99999999\nproperty float x\nproperty float y\nproperty float z\nend_header\n", MODELIO_PLY_LIMIT}
    };
    static const char empty[] = "ply\nformat ascii 1.0\nelement vertex 0\nproperty float x\nproperty float y\nproperty float z\nend_header\n";
    modelio_ply_mesh *mesh = NULL;
    modelio_ply_mesh *out;
    size_t i;
    CHECK(modelio_ply_decode(POINT "0 1 -2", strlen(POINT "0 1 -2"), 8192, &mesh) == MODELIO_PLY_OK);
    CHECK(mesh->vertex_count == 1 && mesh->face_count == 0 && !mesh->faces && !mesh->indices &&
        !mesh->attributes && mesh->vertices[0].rgba[0] == 255 && mesh->vertices[0].rgba[3] == 255);
    out = mesh;
    for (i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        CHECK(modelio_ply_decode(cases[i].data, strlen(cases[i].data), 8192, &out) == cases[i].status && out == mesh);
    }
    CHECK(modelio_ply_decode(NULL, 0, 8192, &out) == MODELIO_PLY_ARGUMENT && out == mesh);
    CHECK(modelio_ply_decode(empty, sizeof(empty) - 1, sizeof(*mesh), &out) == MODELIO_PLY_OK && out != mesh);
    CHECK(out->vertex_count == 0 && out->face_count == 0 && !out->vertices && !out->faces && !out->indices);
    modelio_ply_free(out);
    modelio_ply_free(mesh);
    modelio_ply_free(NULL);
    return 1;
}


/* EN: Mutate each text byte; every result must be owned on success only.
 * RU: Изменить каждый байт текста; владение только при успехе. */
static int mutation(void)
{
    unsigned char data[sizeof(ascii)];
    size_t i;
    for (i = 0; i < sizeof(ascii) - 1; ++i) {
        modelio_ply_mesh *mesh = NULL;
        memcpy(data, ascii, sizeof(ascii));
        data[i] ^= 0x80u;
        if (modelio_ply_decode(data, sizeof(ascii) - 1, 8192, &mesh) == MODELIO_PLY_OK) {
            CHECK(mesh != NULL);
            modelio_ply_free(mesh);
        } else {
            CHECK(mesh == NULL);
        }
    }
    return 1;
}


/* EN: Exact roundtrip and independent wire bytes for each output encoding.
 * RU: Точный круговой обмен и независимые байты каждой кодировки. */
static int export_case(void)
{
    modelio_ply_mesh *mesh = NULL;
    int enc;
    CHECK(modelio_ply_decode(ascii, sizeof(ascii)-1, 8192, &mesh) == MODELIO_PLY_OK);
    mesh->vertices[0].position[0] = FLT_MAX;
    mesh->vertices[0].position[1] = -FLT_MAX;
    mesh->vertices[0].position[2] = FLT_MIN * FLT_EPSILON;
    for (enc = MODELIO_PLY_ASCII; enc <= MODELIO_PLY_BINARY_BE; ++enc) {
        modelio_ply_mesh *decoded = NULL;
        void *bytes = NULL;
        void *same;
        size_t size = 0, same_size, i, j;
        CHECK(modelio_ply_encode(mesh, (modelio_ply_encoding)enc, 8192, &bytes, &size) == MODELIO_PLY_OK);
        CHECK(size > 0 && bytes);
        CHECK(modelio_ply_decode(bytes, size, 8192, &decoded) == MODELIO_PLY_OK);
        CHECK(decoded->vertex_count == 4 && decoded->face_count == 1 && decoded->index_count == 4 &&
            decoded->attributes == mesh->attributes && decoded->faces[0].first_index == 0 &&
            decoded->faces[0].index_count == 4);
        for (i = 0; i < 4; ++i) {
            for (j = 0; j < 3; ++j) {
                CHECK(decoded->vertices[i].position[j] == mesh->vertices[i].position[j]);
                CHECK(!!signbit(decoded->vertices[i].position[j]) == !!signbit(mesh->vertices[i].position[j]));
                CHECK(decoded->vertices[i].normal[j] == mesh->vertices[i].normal[j]);
            }
            CHECK(!memcmp(decoded->vertices[i].rgba, mesh->vertices[i].rgba, 4));
            CHECK(decoded->indices[i] == mesh->indices[i]);
        }
        if (enc != MODELIO_PLY_ASCII) {
            const unsigned char *data = bytes;
            const size_t body = 4u*28u+20u;
            unsigned char expected[20];
            size_t pos = 0;
            CHECK(size > body && !memcmp(data+size-body-11u, "end_header\n", 11u));
            wire(expected, &pos, 0x7f7fffff, 4, enc == MODELIO_PLY_BINARY_BE);
            wire(expected, &pos, 0xff7fffff, 4, enc == MODELIO_PLY_BINARY_BE);
            wire(expected, &pos, 1, 4, enc == MODELIO_PLY_BINARY_BE);
            CHECK(!memcmp(data+size-body, expected, 12));
            CHECK(!memcmp(data+size-body+24, mesh->vertices[0].rgba, 4));
            pos = 0;
            wire(expected, &pos, 4, 4, enc == MODELIO_PLY_BINARY_BE);
            for (i = 0; i < 4; ++i) {
                wire(expected, &pos, i, 4, enc == MODELIO_PLY_BINARY_BE);
            }
            CHECK(!memcmp(data+size-20u, expected, 20));
        }
        same = bytes;
        same_size = size;
        CHECK(modelio_ply_encode(mesh, (modelio_ply_encoding)enc, size-1, &same, &same_size) ==
            MODELIO_PLY_LIMIT && same == bytes && same_size == size);
        CHECK(modelio_ply_encode(mesh, (modelio_ply_encoding)enc, size, &same, &same_size) ==
            MODELIO_PLY_OK && same != bytes && same_size == size && !memcmp(bytes, same, size));
        modelio_ply_free_bytes(same);
        modelio_ply_free_bytes(bytes);
        modelio_ply_free(decoded);
    }
    modelio_ply_free(mesh);
    return 1;
}


/* EN: Reject malformed borrowed meshes without touching output; point cloud.
 * RU: Отклонить неверные заимствованные сетки без изменения выхода; точки. */
static int export_errors(void)
{
    modelio_ply_mesh *mesh = NULL;
    modelio_ply_mesh *decoded = NULL;
    void *bytes = NULL;
    size_t size = 123;
    CHECK(modelio_ply_decode(ascii, sizeof(ascii)-1, 8192, &mesh) == MODELIO_PLY_OK);
    CHECK(modelio_ply_encode(mesh, (modelio_ply_encoding)99, 8192, &bytes, &size) == MODELIO_PLY_ARGUMENT);
    mesh->attributes = MODELIO_PLY_ALPHA;
    CHECK(modelio_ply_encode(mesh, MODELIO_PLY_ASCII, 8192, &bytes, &size) == MODELIO_PLY_MALFORMED);
    mesh->attributes = 0;
    mesh->faces[0].first_index = 1;
    CHECK(modelio_ply_encode(mesh, MODELIO_PLY_ASCII, 8192, &bytes, &size) == MODELIO_PLY_MALFORMED);
    mesh->faces[0].first_index = 0;
    mesh->indices[3] = 4;
    CHECK(modelio_ply_encode(mesh, MODELIO_PLY_BINARY_LE, 8192, &bytes, &size) == MODELIO_PLY_MALFORMED);
    mesh->indices[3] = 3;
    mesh->vertices[0].position[0] = INFINITY;
    CHECK(modelio_ply_encode(mesh, MODELIO_PLY_BINARY_BE, 8192, &bytes, &size) == MODELIO_PLY_MALFORMED);
    CHECK(bytes == NULL && size == 123);
    modelio_ply_free(mesh);
    mesh = NULL;
    CHECK(modelio_ply_decode(POINT "1 2 3", strlen(POINT "1 2 3"), 8192, &mesh) == MODELIO_PLY_OK);
    CHECK(modelio_ply_encode(mesh, MODELIO_PLY_BINARY_LE, 8192, &bytes, &size) == MODELIO_PLY_OK);
    CHECK(modelio_ply_decode(bytes, size, 8192, &decoded) == MODELIO_PLY_OK);
    CHECK(decoded->vertex_count == 1 && !decoded->face_count && !decoded->attributes &&
        decoded->vertices[0].position[2] == 3 && decoded->vertices[0].rgba[3] == 255);
    modelio_ply_free(mesh);
    modelio_ply_free(decoded);
    modelio_ply_free_bytes(bytes);
    modelio_ply_free_bytes(NULL);
    return 1;
}


/* EN/RU: Independent ASCII/LE/BE verification / Независимая проверка ASCII/LE/BE. */
int main(void)
{
    if (!ascii_case() || !binary_case(0) || !binary_case(1) || !errors() || !mutation() || !export_case() || !export_errors()) {
        return 1;
    }
    puts("PLY ASCII, binary LE/BE, point cloud, polygon, attributes, export, limits and rollback: PASS");
    return 0;
}
