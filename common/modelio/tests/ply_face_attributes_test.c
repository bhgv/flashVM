/* Copyright (c) 2026 bhgv
 * EN: Independent face metadata across encodings and interleaved field order.
 * RU: Независимые атрибуты граней во всех кодировках и смешанном порядке полей.
 */
#include "modelio/ply.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"PLY face attributes:%d: %s\n",__LINE__,#x); goto cleanup; } } while (0)
#define CAP 65536u /* Exact test admission ceiling / Предел допуска теста. */
#define VERTICES "element vertex 3\nproperty float x\nproperty float y\nproperty float z\nproperty uchar red\nproperty uchar green\nproperty uchar blue\n"
#define FACE "element face 2\nproperty uchar alpha\nproperty list uchar double texcoord\nproperty double nx\nproperty uchar red\nproperty list ushort uint vertex_indices\nproperty float nz\nproperty uchar blue\nproperty float ny\nproperty uchar green\n"
#define EDGE "element edge 1\nproperty uint vertex1\nproperty uint vertex2\nproperty uchar red\nproperty uchar green\nproperty uchar blue\n"
#define VERTEX_TEXT "0 0 0 1 2 3\n1 0 0 4 5 6\n0 1 0 7 8 9\n"
#define FACE_TEXT "44 6 -0.5 0 1 0 0 2 -2 11 3 0 1 2 3.25 33 0.5 22\n88 6 0 0 0 2 1 0 2 55 3 0 2 1 -3.25 77 -0.5 66\n"
#define EDGE_TEXT "1 2 91 92 93\n"
static const char text[] = "ply\nformat ascii 1.0\n" VERTICES FACE EDGE "end_header\n"
    VERTEX_TEXT FACE_TEXT EDGE_TEXT; /* Original interleaved fixture / Исходная фикстура. */


/* EN: Distinct domains and both polygon rows, preserving order and normals.
 * RU: Раздельные домены и обе грани, сохранённый порядок и нормали. */
static int matches(const modelio_ply_mesh *m)
{
    const unsigned flags = MODELIO_PLY_RGB | MODELIO_PLY_CORNER_UV | MODELIO_PLY_EDGE_RGB |
        MODELIO_PLY_FACE_NORMALS | MODELIO_PLY_FACE_RGB | MODELIO_PLY_FACE_ALPHA;
    const size_t indices[] = {0,1,2,0,2,1};
    const float uv[] = {-0.5f,0,1,0,0,2,0,0,0,2,1,0};
    const unsigned char color0[] = {11,22,33,44}, color1[] = {55,66,77,88};
    return m && m->attributes == flags && m->vertex_count == 3 && m->face_count == 2 &&
        m->edge_count == 1 && m->index_count == 6 &&
        m->vertices[0].rgba[0] == 1 && m->vertices[0].rgba[3] == 255 &&
        m->edges[0].rgba[0] == 91 && m->edges[0].rgba[3] == 255 &&
        m->faces[0].first_index == 0 && m->faces[0].index_count == 3 &&
        m->faces[1].first_index == 3 && m->faces[1].index_count == 3 &&
        !memcmp(m->indices,indices,sizeof(indices)) && !memcmp(m->corner_uv,uv,sizeof(uv)) &&
        !memcmp(m->faces[0].rgba,color0,4) && !memcmp(m->faces[1].rgba,color1,4) &&
        m->faces[0].normal[0] == -2 && m->faces[0].normal[1] == 0.5f &&
        m->faces[0].normal[2] == 3.25f && m->faces[1].normal[0] == 2 &&
        m->faces[1].normal[1] == -0.5f && m->faces[1].normal[2] == -3.25f;
}


/* EN: Independent big/little endian wire words, including binary64.
 * RU: Независимые BE/LE слова формата, в том числе binary64. */
static void scalar(unsigned char **p, uint64_t value, unsigned width, int be)
{
    unsigned i;
    for (i = 0; i < width; ++i) {
        const unsigned shift = (be ? width - 1u - i : i) * 8u;
        *(*p)++ = (unsigned char)(value >> shift);
    }
}


/* EN: Construct independent IEEE raw fixtures, not using the writer.
 * RU: Построить независимые фикстуры raw IEEE, без использования writer. */
static size_t binary(unsigned char *wire, size_t capacity, int be)
{
    const uint32_t xyz[] = {0,0,0,0x3f800000u,0,0,0,0x3f800000u,0};
    const uint64_t coords[] = {UINT64_C(0xbfe0000000000000),0,UINT64_C(0x3ff0000000000000),0,0,
        UINT64_C(0x4000000000000000),0,0,0,UINT64_C(0x4000000000000000),
        UINT64_C(0x3ff0000000000000),0};
    const char *format = be ? "binary_big_endian" : "binary_little_endian";
    int n = snprintf((char *)wire,capacity,"ply\nformat %s 1.0\n" VERTICES FACE EDGE "end_header\n",format);
    unsigned char *p;
    unsigned i,j;
    if (n < 0 || (size_t)n >= capacity || capacity - (size_t)n < 256u) {
        return 0;
    }
    p = wire+n;
    for (i = 0; i < 3u; ++i) {
        for (j = 0; j < 3u; ++j) {
            scalar(&p,xyz[3u*i+j],4,be);
        }
        *p++ = (unsigned char)(3u*i+1u);
        *p++ = (unsigned char)(3u*i+2u);
        *p++ = (unsigned char)(3u*i+3u);
    }
    for (i = 0; i < 2u; ++i) {
        *p++ = i ? 88 : 44;
        *p++ = 6;
        for (j = 0; j < 6u; ++j) {
            scalar(&p,coords[6u*i+j],8,be);
        }
        scalar(&p,i ? UINT64_C(0x4000000000000000) : UINT64_C(0xc000000000000000),8,be);
        *p++ = i ? 55 : 11;
        scalar(&p,3,2,be);
        scalar(&p,0,4,be);
        scalar(&p,i ? 2 : 1,4,be);
        scalar(&p,i ? 1 : 2,4,be);
        scalar(&p,i ? 0xc0500000u : 0x40500000u,4,be);
        *p++ = i ? 77 : 33;
        scalar(&p,i ? 0xbf000000u : 0x3f000000u,4,be);
        *p++ = i ? 66 : 22;
    }
    scalar(&p,1,4,be);
    scalar(&p,2,4,be);
    *p++ = 91; *p++ = 92; *p++ = 93;
    return (size_t)(p-wire);
}


/* EN: Exact cap, transaction rollback, all encodings, every binary prefix.
 * RU: Точный лимит, откат, все кодировки, каждый усечённый binary префикс. */
static int roundtrip(void)
{
    modelio_ply_mesh *m = NULL, *copy = NULL, *sentinel;
    void *encoded = NULL, *unchanged;
    size_t size = 0, n, j;
    unsigned char wire[2048];
    const size_t budget = sizeof(*m)+3u*sizeof(*m->vertices)+2u*sizeof(*m->faces)+
        6u*sizeof(*m->indices)+12u*sizeof(float)+sizeof(*m->edges);
    int ok = 0;
    unsigned i;
    CHECK(modelio_ply_decode(text,sizeof(text)-1,budget,&m) == MODELIO_PLY_OK && matches(m));
    sentinel = m;
    CHECK(modelio_ply_decode(text,sizeof(text)-1,budget-1,&sentinel) == MODELIO_PLY_LIMIT && sentinel == m);
    for (i = 0; i < 3u; ++i) {
        CHECK(modelio_ply_encode(m,(modelio_ply_encoding)i,CAP,&encoded,&size) == MODELIO_PLY_OK);
        CHECK(modelio_ply_decode(encoded,size,budget,&copy) == MODELIO_PLY_OK && matches(copy));
        modelio_ply_free(copy); copy = NULL;
        unchanged = encoded; n = size;
        CHECK(modelio_ply_encode(m,(modelio_ply_encoding)i,size-1,&unchanged,&n) == MODELIO_PLY_LIMIT &&
            unchanged == encoded && n == size);
        modelio_ply_free_bytes(encoded); encoded = NULL;
    }
    for (i = 0; i < 2u; ++i) {
        n = binary(wire,sizeof(wire),(int)i);
        CHECK(n && modelio_ply_decode(wire,n,budget,&copy) == MODELIO_PLY_OK && matches(copy));
        modelio_ply_free(copy); copy = NULL;
        for (j = 0; j < n; ++j) {
            sentinel = m;
            CHECK(modelio_ply_decode(wire,j,budget,&sentinel) != MODELIO_PLY_OK && sentinel == m);
        }
    }
    m->faces[1].normal[2] = INFINITY;
    unchanged = m; n = 123;
    CHECK(modelio_ply_encode(m,MODELIO_PLY_ASCII,CAP,&unchanged,&n) == MODELIO_PLY_MALFORMED &&
        unchanged == m && n == 123);
    m->faces[1].normal[2] = -3.25f;
    m->attributes &= ~MODELIO_PLY_FACE_RGB;
    CHECK(modelio_ply_encode(m,MODELIO_PLY_BINARY_LE,CAP,&unchanged,&n) == MODELIO_PLY_MALFORMED &&
        unchanged == m && n == 123);
    ok = 1;
cleanup:
    modelio_ply_free(m);
    modelio_ply_free(copy);
    modelio_ply_free_bytes(encoded);
    return ok;
}


/* EN: Reject ambiguous/incomplete scalar groups and values; preserve
 * explicit empty face schema and defaults when attributes are absent.
 * RU: Отклонить неоднозначные/неполные группы и значения; сохранить
 * явную пустую схему граней и значения по умолчанию. */
static int invalid_and_empty(void)
{
    const char *invalid[] = {
        "property uchar alpha\n", "property float nx\n", "property uchar red\nproperty uchar green\n",
        "property float nx\nproperty float ny\nproperty float nz\nproperty double nx\n",
        "property ushort red\nproperty uchar green\nproperty uchar blue\n", "property float quality\n"
    };
    const char *bad_values[] = {"256 2 3", "-1 2 3", "1 2 3 4"};
    const char empty[] = "ply\nformat ascii 1.0\n" VERTICES
        "element face 0\nproperty list uint uint vertex_indices\nproperty float nx\nproperty float ny\nproperty float nz\n"
        "property uchar red\nproperty uchar green\nproperty uchar blue\nend_header\n" VERTEX_TEXT;
    const char defaults[] = "ply\nformat ascii 1.0\n" VERTICES
        "element face 1\nproperty list uchar uint vertex_indices\nend_header\n" VERTEX_TEXT "3 0 1 2\n";
    char wire[1024];
    modelio_ply_mesh *m = NULL, *copy = NULL;
    void *output = NULL;
    size_t size = 0, i;
    int n, ok = 0;
    for (i = 0; i < sizeof(invalid)/sizeof(*invalid); ++i) {
        n = snprintf(wire,sizeof(wire),"ply\nformat ascii 1.0\n" VERTICES
            "element face 1\nproperty list uchar uint vertex_indices\n%send_header\n" VERTEX_TEXT "3 0 1 2\n",invalid[i]);
        CHECK(n > 0 && (size_t)n < sizeof(wire) && modelio_ply_decode(wire,(size_t)n,CAP,&m) != MODELIO_PLY_OK && !m);
    }
    for (i = 0; i < sizeof(bad_values)/sizeof(*bad_values); ++i) {
        n = snprintf(wire,sizeof(wire),"ply\nformat ascii 1.0\n" VERTICES
            "element face 1\nproperty list uchar uint vertex_indices\nproperty uchar red\nproperty uchar green\n"
            "property uchar blue\nend_header\n" VERTEX_TEXT "3 0 1 2 %s\n",bad_values[i]);
        CHECK(n > 0 && (size_t)n < sizeof(wire) &&
            modelio_ply_decode(wire,(size_t)n,CAP,&m) == MODELIO_PLY_MALFORMED && !m);
    }
    CHECK(modelio_ply_decode(empty,sizeof(empty)-1,CAP,&m) == MODELIO_PLY_OK && !m->face_count && !m->faces);
    CHECK(m->attributes == (MODELIO_PLY_RGB | MODELIO_PLY_FACE_RGB | MODELIO_PLY_FACE_NORMALS));
    CHECK(modelio_ply_encode(m,MODELIO_PLY_BINARY_BE,CAP,&output,&size) == MODELIO_PLY_OK &&
        modelio_ply_decode(output,size,CAP,&copy) == MODELIO_PLY_OK && copy->attributes == m->attributes);
    modelio_ply_free(copy); copy = NULL;
    modelio_ply_free(m); m = NULL;
    CHECK(modelio_ply_decode(defaults,sizeof(defaults)-1,CAP,&m) == MODELIO_PLY_OK);
    CHECK(m->faces[0].rgba[0] == 255 && m->faces[0].rgba[3] == 255 &&
        m->faces[0].normal[0] == 0 && m->faces[0].normal[2] == 0);
    ok = 1;
cleanup:
    modelio_ply_free(copy);
    modelio_ply_free(m);
    modelio_ply_free_bytes(output);
    return ok;
}


/* EN/RU: Independent executable / Независимый тест. */
int main(void)
{
    if (!roundtrip() || !invalid_and_empty()) {
        return 1;
    }
    puts("PLY face attributes: ordered normal/RGBA, UV, binary LE/BE, caps and rollback PASS");
    return 0;
}
