/* Copyright (c) 2026 bhgv
 * EN: Independent PLY edge fixtures, mixed element order, colors and bounds.
 * RU: Независимые фикстуры рёбер PLY, порядок элементов, цвета и лимиты.
 */
#include "modelio/ply.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"PLY edge:%d: %s\n",__LINE__,#x); goto cleanup; } } while (0)
#define VERTEX_HEADER "element vertex 3\nproperty float x\nproperty float y\nproperty float z\n"
#define EDGE_HEADER "element edge 2\nproperty uchar alpha\nproperty short vertex2\nproperty uchar blue\nproperty uint vertex1\nproperty uchar red\nproperty uchar green\n"
#define FACE_HEADER "element face 1\nproperty list uchar int vertex_indices\n"
#define ASCII_VERTICES "0 0 0\n1 0 0\n0 1 0\n"
#define ASCII_EDGES "78 2 56 0 12 34\n12 2 11 2 9 10\n"
#define ASCII_FACE "3 0 1 2\n"
#define MAX_BYTES 65536u /* Test output/preflight cap / Предел теста. */

static const char mixed[] = "ply\nformat ascii 1.0\n" VERTEX_HEADER EDGE_HEADER
    FACE_HEADER "end_header\n" ASCII_VERTICES ASCII_EDGES ASCII_FACE; /* Edges first / Рёбра первыми. */


/* EN: Compare each lane and independent face; no inferred edges.
 * RU: Проверить все компоненты и независимую грань; без вывода рёбер. */
static int matches(const modelio_ply_mesh *m)
{
    return m && m->vertex_count == 3 && m->face_count == 1 && m->index_count == 3 &&
        m->edge_count == 2 && m->attributes == (MODELIO_PLY_EDGE_RGB | MODELIO_PLY_EDGE_ALPHA) &&
        m->indices[0] == 0 && m->indices[2] == 2 && m->vertices[0].rgba[0] == 255 &&
        m->edges[0].vertex[0] == 0 && m->edges[0].vertex[1] == 2 &&
        m->edges[0].rgba[0] == 12 && m->edges[0].rgba[1] == 34 &&
        m->edges[0].rgba[2] == 56 && m->edges[0].rgba[3] == 78 &&
        m->edges[1].vertex[0] == 2 && m->edges[1].vertex[1] == 2 &&
        m->edges[1].rgba[0] == 9 && m->edges[1].rgba[1] == 10 &&
        m->edges[1].rgba[2] == 11 && m->edges[1].rgba[3] == 12;
}


/* EN: Build independent raw integer words of width 2/4, endian selected.
 * RU: Записать независимые целые слова шириной 2/4, выбранный endian. */
static void scalar(unsigned char **cursor, uint32_t value, unsigned width, int be)
{
    unsigned i;
    for (i = 0; i < width; ++i) {
        const unsigned shift = (be ? width - 1u - i : i) * 8u;
        *(*cursor)++ = (unsigned char)(value >> shift);
    }
}


/* EN: Construct independent header and raw IEEE32 vertices plus edge records.
 * RU: Построить независимый заголовок, raw IEEE32 вершины и записи рёбер. */
static size_t binary(unsigned char *wire, size_t capacity, int be)
{
    const char *format = be ? "binary_big_endian" : "binary_little_endian";
    const uint32_t xyz[] = {0,0,0,0x3f800000u,0,0,0,0x3f800000u,0};
    const int n = snprintf((char *)wire,capacity,
        "ply\nformat %s 1.0\n" VERTEX_HEADER EDGE_HEADER FACE_HEADER "end_header\n",format);
    unsigned char *p;
    unsigned i;
    if (n < 0 || (size_t)n >= capacity || capacity - (size_t)n < 69u) {
        return 0;
    }
    p = wire + n;
    for (i = 0; i < sizeof(xyz)/sizeof(xyz[0]); ++i) {
        scalar(&p,xyz[i],4,be);
    }
    *p++ = 78;
    scalar(&p,2,2,be);
    *p++ = 56;
    scalar(&p,0,4,be);
    *p++ = 12;
    *p++ = 34;
    *p++ = 12;
    scalar(&p,2,2,be);
    *p++ = 11;
    scalar(&p,2,4,be);
    *p++ = 9;
    *p++ = 10;
    *p++ = 3;
    scalar(&p,0,4,be);
    scalar(&p,1,4,be);
    scalar(&p,2,4,be);
    return (size_t)(p-wire);
}


/* EN: Decode exact budget, round-trip three output encodings, reject forged
 * endpoint and color mask, every truncated binary prefix, unchanged outputs.
 * RU: Точный лимит, три формата обратной записи, ложный индекс и маска,
 * каждый усечённый binary префикс, неизменные выходы. */
static int roundtrip(void)
{
    modelio_ply_mesh *m = NULL, *copy = NULL, *same;
    void *encoded = NULL, *before;
    size_t bytes = 0, n, i;
    unsigned char wire[1024];
    const size_t budget = sizeof(*m)+3u*sizeof(*m->vertices)+sizeof(*m->faces)+
        3u*sizeof(*m->indices)+2u*sizeof(*m->edges);
    int ok = 0;
    CHECK(modelio_ply_decode(mixed,sizeof(mixed)-1,budget,&m) == MODELIO_PLY_OK && matches(m));
    same = m;
    CHECK(modelio_ply_decode(mixed,sizeof(mixed)-1,budget-1,&same) == MODELIO_PLY_LIMIT && same == m);
    for (i = 0; i < 3u; ++i) {
        const modelio_ply_encoding enc = (modelio_ply_encoding)i;
        CHECK(modelio_ply_encode(m,enc,MAX_BYTES,&encoded,&bytes) == MODELIO_PLY_OK);
        before = encoded;
        n = bytes;
        CHECK(modelio_ply_encode(m,enc,bytes-1,&before,&n) == MODELIO_PLY_LIMIT &&
            before == encoded && n == bytes);
        CHECK(modelio_ply_decode(encoded,bytes,budget,&copy) == MODELIO_PLY_OK && matches(copy));
        modelio_ply_free(copy);
        copy = NULL;
        modelio_ply_free_bytes(encoded);
        encoded = NULL;
    }
    for (i = 0; i < 2u; ++i) {
        size_t cut;
        n = binary(wire,sizeof(wire),(int)i);
        CHECK(n && modelio_ply_decode(wire,n,budget,&copy) == MODELIO_PLY_OK && matches(copy));
        for (cut = 0; cut < n; ++cut) {
            same = copy;
            CHECK(modelio_ply_decode(wire,cut,budget,&same) != MODELIO_PLY_OK && same == copy);
        }
        modelio_ply_free(copy);
        copy = NULL;
    }
    before = wire;
    n = 123;
    m->edges[1].vertex[0] = m->vertex_count;
    CHECK(modelio_ply_encode(m,MODELIO_PLY_ASCII,MAX_BYTES,&before,&n) == MODELIO_PLY_MALFORMED &&
        before == wire && n == 123);
    m->edges[1].vertex[0] = 2;
    m->edge_count = (size_t)-1;
    CHECK(modelio_ply_encode(m,MODELIO_PLY_ASCII,MAX_BYTES,&before,&n) == MODELIO_PLY_LIMIT &&
        before == wire && n == 123);
    m->edge_count = 2;
    m->attributes = MODELIO_PLY_EDGE_ALPHA;
    CHECK(modelio_ply_encode(m,MODELIO_PLY_ASCII,MAX_BYTES,&before,&n) == MODELIO_PLY_MALFORMED);
    ok = 1;
cleanup:
    modelio_ply_free(m);
    modelio_ply_free(copy);
    modelio_ply_free_bytes(encoded);
    return ok;
}


/* EN: Edge-only and empty colored schema after vertices; no color defaults
 * invented in flags, preserve missing alpha as 255, reject invalid schemas.
 * RU: Только рёбра и пустая цветная схема после вершин; флаги без выдуманного
 * цвета, отсутствующая alpha 255, отклонить неверные схемы. */
static int schema(void)
{
    static const char base[] = "ply\nformat ascii 1.0\n" VERTEX_HEADER;
    static const char *const invalid[] = {
        "element edge 1\nproperty int vertex1\nend_header\n" ASCII_VERTICES "0\n",
        "element edge 1\nproperty int vertex1\nproperty uint vertex2\nproperty uchar red\nend_header\n" ASCII_VERTICES "0 1 255\n",
        "element edge 1\nproperty int vertex1\nproperty int vertex2\nproperty uchar alpha\nend_header\n" ASCII_VERTICES "0 1 255\n",
        "element edge 1\nproperty float vertex1\nproperty int vertex2\nend_header\n" ASCII_VERTICES "0 1\n",
        "element edge 1\nproperty int vertex1\nproperty int vertex1\nproperty int vertex2\nend_header\n" ASCII_VERTICES "0 0 1\n",
        "element edge 1\nproperty int vertex1\nproperty int vertex2\nproperty uchar material\nend_header\n" ASCII_VERTICES "0 1 1\n",
        "element edge 1\nproperty int vertex1\nproperty int vertex2\nend_header\n" ASCII_VERTICES "-1 1\n",
        "element edge 1\nproperty int vertex1\nproperty int vertex2\nend_header\n" ASCII_VERTICES "0 3\n",
        "element edge 1\nproperty int vertex1\nproperty int vertex2\nend_header\n" ASCII_VERTICES "0 1 2\n"
    }; /* Deliberate malformed/unsupported examples / Ошибочные примеры. */
    static const char plain[] = "ply\nformat ascii 1.0\n" VERTEX_HEADER
        "element edge 2\nproperty int vertex2\nproperty uchar vertex1\nend_header\n"
        ASCII_VERTICES "1 0\n1 0\n"; /* Duplicate preserved / Дубликат сохраняется. */
    static const char colored[] = "ply\nformat ascii 1.0\n" VERTEX_HEADER
        "element edge 1\nproperty uchar green\nproperty int vertex1\n"
        "property uchar blue\nproperty uint vertex2\nproperty uchar red\nend_header\n"
        ASCII_VERTICES "7 1 8 0 6\n";
    static const char empty[] = "ply\nformat ascii 1.0\n" VERTEX_HEADER
        "element edge 0\nproperty int vertex1\nproperty int vertex2\n"
        "property uchar red\nproperty uchar green\nproperty uchar blue\nend_header\n" ASCII_VERTICES;
    modelio_ply_mesh *m = NULL, *copy = NULL, *same;
    void *bytes = NULL;
    size_t size = 0, i;
    char text[1024];
    int ok = 0;
    CHECK(modelio_ply_decode(plain,sizeof(plain)-1,MAX_BYTES,&m) == MODELIO_PLY_OK);
    CHECK(m->edge_count == 2 && !m->face_count && !m->attributes &&
        m->edges[0].vertex[1] == 1 && m->edges[1].vertex[0] == 0 && m->edges[1].rgba[3] == 255);
    for (i = 0; i < sizeof(invalid)/sizeof(invalid[0]); ++i) {
        const int n = snprintf(text,sizeof(text),"%s%s",base,invalid[i]);
        same = m;
        CHECK(n > 0 && (size_t)n < sizeof(text));
        CHECK(modelio_ply_decode(text,(size_t)n,MAX_BYTES,&same) != MODELIO_PLY_OK && same == m);
    }
    CHECK(modelio_ply_decode(colored,sizeof(colored)-1,MAX_BYTES,&copy) == MODELIO_PLY_OK &&
        copy->edge_count == 1 && copy->attributes == MODELIO_PLY_EDGE_RGB &&
        copy->edges[0].vertex[0] == 1 && copy->edges[0].vertex[1] == 0 &&
        copy->edges[0].rgba[0] == 6 && copy->edges[0].rgba[1] == 7 &&
        copy->edges[0].rgba[2] == 8 && copy->edges[0].rgba[3] == 255);
    modelio_ply_free(copy);
    copy = NULL;
    CHECK(modelio_ply_decode(empty,sizeof(empty)-1,MAX_BYTES,&copy) == MODELIO_PLY_OK &&
        !copy->edge_count && !copy->edges && copy->attributes == MODELIO_PLY_EDGE_RGB);
    CHECK(modelio_ply_encode(copy,MODELIO_PLY_BINARY_LE,MAX_BYTES,&bytes,&size) == MODELIO_PLY_OK);
    modelio_ply_free(copy);
    copy = NULL;
    CHECK(modelio_ply_decode(bytes,size,MAX_BYTES,&copy) == MODELIO_PLY_OK &&
        !copy->edge_count && copy->attributes == MODELIO_PLY_EDGE_RGB);
    ok = 1;
cleanup:
    modelio_ply_free(m);
    modelio_ply_free(copy);
    modelio_ply_free_bytes(bytes);
    return ok;
}


/* EN: Run independent round-trip and schema cases.
 * RU: Независимые проверки обмена и схем. */
int main(void)
{
    if (!roundtrip() || !schema()) {
        return EXIT_FAILURE;
    }
    puts("PLY explicit edge endpoints, order, independent RGBA, endian, caps and rollback: PASS");
    return EXIT_SUCCESS;
}
