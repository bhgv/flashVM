/* Copyright (c) 2026 bhgv
 * EN: Export one indexed triangle mesh to a canonical local GLB.
 * RU: Экспорт одной индексированной сетки в канонический локальный GLB.
 */
#include "modelio/gltf.h"
#include "glb_private.h"
#include "text_decimal.h"
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* EN/RU: Fixed generated schema, four views/accessors and six float strings;
 * no variable text or model-sized JSON scratch / Фиксированная схема, четыре
 * view/accessor и шесть строк float; без переменного текста и буфера сетки. */
#define GLTF_SCHEMA_BYTES (1200u + 6u * MODELIO_TEXT_FLOAT_BYTES + 30u * (3u * sizeof(size_t) + 1u))

typedef struct MeshLayout {
    size_t pos; /* Bytes in POSITION / Байты POSITION. */
    size_t normal; /* Bytes in NORMAL or zero / Байты NORMAL или ноль. */
    size_t uv; /* Bytes in TEXCOORD_0 or zero / Байты TEXCOORD_0 или ноль. */
    size_t indices; /* Bytes in index accessor / Байты индексов. */
    size_t width; /* Index width / Ширина индекса. */
    size_t total; /* Total raw BIN bytes / Общие байты BIN. */
    unsigned component; /* glTF componentType / Код компонента. */
    float lower[3]; /* POSITION minima / Минимумы. */
    float upper[3]; /* POSITION maxima / Максимумы. */
} MeshLayout;

typedef struct JsonText {
    char text[GLTF_SCHEMA_BYTES]; /* Fixed schema scratch / Буфер схемы. */
    size_t size; /* Bytes without NUL / Байты без NUL. */
} JsonText;


/* EN/RU: Verify IEEE float and integer representation / Проверить float
 * IEEE и представление целого. Return supported flag / Признак поддержки.
 */
static int binary32_supported(void)
{
    float one = 1.0f;
    uint32_t bits = 0;
    if (sizeof(float) != sizeof(bits) || FLT_RADIX != 2 || FLT_MANT_DIG != 24 ||
        FLT_MAX_EXP != 128) {
        return 0;
    }
    memcpy(&bits, &one, sizeof(bits));
    return bits == UINT32_C(0x3f800000);
}


/* EN/RU: Scan vertices and derive exact extrema / Проверить вершины и
 * получить экстремумы. m: stable mesh / сетка; l: bounds / границы.
 */
static int bounds(const modelio_gltf_mesh *m, MeshLayout *l)
{
    size_t i, k;
    for (i = 0; i < m->vertex_count; ++i) {
        const modelio_gltf_vertex *v = m->vertices + i;
        for (k = 0; k < 3; ++k) {
            if (!isfinite(v->position[k]) || (m->has_normals && !isfinite(v->normal[k]))) {
                return 0;
            }
            if (!i || v->position[k] < l->lower[k]) {
                l->lower[k] = v->position[k];
            }
            if (!i || v->position[k] > l->upper[k]) {
                l->upper[k] = v->position[k];
            }
        }
        if (m->has_texcoords && (!isfinite(v->texcoord[0]) || !isfinite(v->texcoord[1]))) {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: Verify counts, arrays, indices, geometry and plan checked BIN /
 * Проверить числа, массивы, индексы, геометрию и вычислить BIN.
 * m: input / вход; cap: wire budget / бюджет; l: layout / структура.
 */
static modelio_glb_status plan(const modelio_gltf_mesh *m, size_t cap, MeshLayout *l)
{
    size_t limit = cap;
    size_t largest = 0, i, vertex_width;
    /* Same geometry integer range as ModelIO reader. */
    if (limit > INT_MAX - 1u) {
        limit = INT_MAX - 1u;
    }
    if (!m->vertex_count || !m->index_count || m->index_count % 3 ||
        !m->vertices || !m->indices || m->has_normals > 1 || m->has_texcoords > 1 ||
        m->has_material > 1) {
        return MODELIO_GLB_MALFORMED;
    }
    if (m->has_material || !binary32_supported()) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    vertex_width = 12 + (m->has_normals ? 12 : 0) + (m->has_texcoords ? 8 : 0);
    if (m->vertex_count > limit / vertex_width ||
        m->vertex_count > SIZE_MAX / sizeof(*m->vertices) ||
        m->index_count > SIZE_MAX / sizeof(*m->indices)) {
        return MODELIO_GLB_LIMIT;
    }
    l->pos = m->vertex_count * 12;
    l->normal = m->has_normals ? l->pos : 0;
    l->uv = m->has_texcoords ? m->vertex_count * 8 : 0;
    l->total = l->pos + l->normal + l->uv;
    if (m->index_count > limit - l->total) {
        return MODELIO_GLB_LIMIT;
    }
    for (i = 0; i < m->index_count; ++i) {
        size_t value = m->indices[i];
        if (value >= m->vertex_count || (uintmax_t)value >= UINT32_MAX) {
            return MODELIO_GLB_MALFORMED;
        }
        if (value > largest) {
            largest = value;
        }
    }
    l->width = largest < 255 ? 1 : (largest < 65535 ? 2 : 4);
    l->component = l->width == 1 ? 5121u : (l->width == 2 ? 5123u : 5125u);
    if (m->index_count > (limit - l->total) / l->width) {
        return MODELIO_GLB_LIMIT;
    }
    l->indices = m->index_count * l->width;
    l->total += l->indices;
    if (!bounds(m, l)) {
        return MODELIO_GLB_MALFORMED;
    }
    return MODELIO_GLB_OK;
}


/* EN/RU: Append generated JSON text / Дописать генерируемый JSON.
 * j: fixed scratch / буфер; fmt and args: known format/values / формат/значения.
 */
static int append(JsonText *j, const char *fmt, ...)
{
    int n;
    va_list ap;
    va_start(ap, fmt);
    n = vsnprintf(j->text + j->size, sizeof(j->text) - j->size, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof(j->text) - j->size) {
        return 0;
    }
    j->size += (size_t)n;
    return 1;
}


/* EN/RU: Emit one bufferView / Записать bufferView.
 * j: JSON / JSON; off,n: byte range / диапазон; target: GL enum / код.
 */
static int view(JsonText *j, size_t off, size_t n, unsigned target)
{
    return append(j, "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu,\"target\":%u}", off, n, target);
}


/* EN/RU: Emit bounds as locale-independent decimal triple / Записать
 * границы десятичной тройкой независимо от локали. j: JSON; v: finite XYZ / XYZ.
 */
static int triple(JsonText *j, const float v[3])
{
    char a[MODELIO_TEXT_FLOAT_BYTES];
    char b[MODELIO_TEXT_FLOAT_BYTES];
    char c[MODELIO_TEXT_FLOAT_BYTES];
    return modelio_text_format_float(v[0], a) &&
        modelio_text_format_float(v[1], b) &&
        modelio_text_format_float(v[2], c) &&
        append(j, "[%s,%s,%s]", a, b, c);
}


/* EN/RU: Generate fixed schema for scene/node/mesh/attributes and indices /
 * Создать фиксированную схему сцены/узла/сетки/атрибутов и индексов.
 * m: input flags/counts / признаки и числа; l: plan / план; j: JSON.
 */
static int schema(const modelio_gltf_mesh *m, const MeshLayout *l, JsonText *j)
{
    unsigned next = 1;
    unsigned normal = 0;
    unsigned uv = 0;
    if (!append(j, "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":%zu}],\"bufferViews\":[", l->total) ||
        !view(j, 0, l->pos, 34962u)) {
        return 0;
    }
    if (l->normal && (!append(j, ",") || !view(j, l->pos, l->normal, 34962u))) {
        return 0;
    }
    if (l->uv && (!append(j, ",") || !view(j, l->pos + l->normal, l->uv, 34962u))) {
        return 0;
    }
    if (!append(j, ",") || !view(j, l->pos + l->normal + l->uv, l->indices, 34963u) ||
        !append(j, "],\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\",\"min\":", m->vertex_count) ||
        !triple(j, l->lower) || !append(j, ",\"max\":") || !triple(j, l->upper) ||
        !append(j, "}")) {
        return 0;
    }
    if (l->normal) {
        normal = next++;
        if (!append(j, ",{\"bufferView\":%u,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\"}", normal, m->vertex_count)) {
            return 0;
        }
    }
    if (l->uv) {
        uv = next++;
        if (!append(j, ",{\"bufferView\":%u,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC2\"}", uv, m->vertex_count)) {
            return 0;
        }
    }
    if (!append(j, ",{\"bufferView\":%u,\"componentType\":%u,\"count\":%zu,\"type\":\"SCALAR\"}],"
        "\"meshes\":[{\"primitives\":[{\"mode\":4,\"indices\":%u,\"attributes\":{\"POSITION\":0",
        next, l->component, m->index_count, next)) {
        return 0;
    }
    if ((normal && !append(j, ",\"NORMAL\":%u", normal)) ||
        (uv && !append(j, ",\"TEXCOORD_0\":%u", uv))) {
        return 0;
    }
    return append(j, "}}]}],\"nodes\":[{\"mesh\":0}],\"scenes\":[{\"nodes\":[0]}],\"scene\":0}");
}


/* EN/RU: Store little-endian word / Записать слово LE.
 * dst: writable bytes / выход; value: bits / биты; width: bytes / байты.
 */
static void word(unsigned char *dst, uint32_t value, size_t width)
{
    size_t k;
    for (k = 0; k < width; ++k) {
        dst[k] = (unsigned char)(value >> (8u * k));
    }
}


/* EN/RU: Store float components losslessly / Записать компоненты float
 * без потерь. dst: writable range / выход; src,n: components / компоненты.
 */
static void vector(unsigned char *dst, const float *src, size_t n)
{
    size_t k;
    for (k = 0; k < n; ++k) {
        uint32_t bits;
        memcpy(&bits, src + k, sizeof(bits));
        word(dst + k * 4, bits, 4);
    }
}


/* EN/RU: Fill checked BIN directly in final allocation / Записать проверенный
 * BIN прямо в итоговое выделение. m: stable mesh / сетка; l: layout / план;
 * bin: destination / выход.
 */
static void payload(const modelio_gltf_mesh *m, const MeshLayout *l, unsigned char *bin)
{
    size_t i;
    for (i = 0; i < m->vertex_count; ++i) {
        const modelio_gltf_vertex *v = m->vertices + i;
        vector(bin + i * 12, v->position, 3);
        if (l->normal) {
            vector(bin + l->pos + i * 12, v->normal, 3);
        }
        if (l->uv) {
            vector(bin + l->pos + l->normal + i * 8, v->texcoord, 2);
        }
    }
    for (i = 0; i < m->index_count; ++i) {
        word(bin + l->pos + l->normal + l->uv + i * l->width,
            (uint32_t)m->indices[i], l->width);
    }
}


/* EN/RU: Export exact owned GLB, unchanged outputs on error / Записать
 * точный владеющий GLB, выходы неизменны при ошибке. mesh: stable input /
 * вход; max_bytes: exact output cap / бюджет; out,out_size: result / результат.
 */
modelio_glb_status modelio_gltf_encode_mesh(const modelio_gltf_mesh *mesh,
    size_t max_bytes, void **out, size_t *out_size)
{
    MeshLayout layout;
    ModelioGlbLayout glb;
    JsonText json;
    modelio_glb_status status;
    unsigned char *bytes;
    if (!mesh || !out || !out_size) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = plan(mesh, max_bytes, &layout);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    json.size = 0;
    if (!schema(mesh, &layout, &json)) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    status = modelio_glb_layout(json.size, layout.total, 1, max_bytes, &glb);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    status = modelio_glb_json((const unsigned char *)json.text, json.size);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    bytes = modelio_glb_allocate(&glb);
    if (!bytes) {
        return MODELIO_GLB_MEMORY;
    }
    memcpy(bytes + 20, json.text, json.size);
    payload(mesh, &layout, bytes + 28 + glb.json_padded);
    *out = bytes;
    *out_size = glb.total;
    return MODELIO_GLB_OK;
}
