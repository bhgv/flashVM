/* Copyright (c) 2026 bhgv
 * EN: Independent area, coverage, corner provenance and failure oracles.
 * RU: Независимые проверки площади, покрытия, исходных углов и отказов.
 */
#include "modelio/obj_triangulate.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "OBJ triangulation:%d: %s\n", __LINE__, #e); return 0; } } while (0)

static const char fixture[] =
    "v 0 0 0\nv 3 0 0 1\nv 3 1 0\nv 1 1 0\nv 1 3 0\nv 0 3 0\n"
    "vt .2 .3\nvt .5 .6\nvn 0 0 1\nvn 0 0 -1\n"
    "usemtl first\nf 1/1/1 2/2 3//1 4 5/1/1 6/2/1\n"
    "usemtl reverse\nf 6/1/2 5/2 4//2 3 2/1/2 1/2/2\n";

static const float *position(const modelio_obj_mesh *m, size_t corner)
{
    return m->positions[m->corners[corner].position].xyzw;
}

static double edge(const float *a, const float *b, double x, double y)
{
    return (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]);
}

/* True inside each triangle, allowing edges. Flag an ambiguous test point. */
static int membership(const modelio_obj_mesh *m, const modelio_obj_triangle *t,
    double x, double y, int *boundary)
{
    const float *a = position(m, t->corner[0]);
    const float *b = position(m, t->corner[1]);
    const float *c = position(m, t->corner[2]);
    double u = edge(a, b, x, y), v = edge(b, c, x, y), w = edge(c, a, x, y);
    if (t->face) { u = -u; v = -v; w = -w; }
    if (u < -1e-10 || v < -1e-10 || w < -1e-10) return 0;
    if (fabs(u) < 1e-10 || fabs(v) < 1e-10 || fabs(w) < 1e-10) *boundary = 1;
    return 1;
}

static int concave(void)
{
    modelio_obj_mesh *m = NULL;
    modelio_obj_triangle *t = NULL, *again = NULL;
    size_t n = 0, count = 0, i, face, x, y;
    double area[2] = {0, 0};
    unsigned int seen[2] = {0, 0};
    modelio_obj_corner saved[12];
    CHECK(modelio_obj_decode(fixture, sizeof(fixture) - 1, 8192, &m) == MODELIO_OBJ_OK);
    CHECK(m->corner_count == 12 && m->face_count == 2);
    memcpy(saved, m->corners, sizeof(saved));
    CHECK(modelio_obj_triangulate(m, 8192, 100000, &t, &n) == MODELIO_OBJ_OK && n == 8);
    CHECK(modelio_obj_triangulate(m, 8192, 100000, &again, &count) == MODELIO_OBJ_OK && count == n);
    for (i = 0; i < n; ++i) {
        size_t k;
        const float *a = position(m, t[i].corner[0]);
        const float *b = position(m, t[i].corner[1]);
        const float *c = position(m, t[i].corner[2]);
        double signed_area = edge(a, b, c[0], c[1]) * 0.5;
        CHECK(t[i].face == i / 4 && t[i].face == again[i].face);
        CHECK(signed_area * (t[i].face ? -1 : 1) > 0);
        area[t[i].face] += signed_area;
        for (k = 0; k < 3; ++k) {
            CHECK(t[i].corner[k] >= t[i].face * 6 && t[i].corner[k] < (t[i].face + 1) * 6);
            CHECK(t[i].corner[k] == again[i].corner[k]);
            seen[t[i].face] |= 1U << (t[i].corner[k] - t[i].face * 6);
        }
    }
    CHECK(area[0] == 5.0 && area[1] == -5.0 && seen[0] == 63 && seen[1] == 63);
    CHECK(!memcmp(saved, m->corners, sizeof(saved)) && m->directive_count == 2);
    for (face = 0; face < 2; ++face) {
        size_t checked = 0;
        for (x = 0; x < 30; ++x) for (y = 0; y < 30; ++y) {
            double px = (x + .23) / 10.0, py = (y + .67) / 10.0;
            int boundary = 0, hit = 0;
            for (i = face * 4; i < face * 4 + 4; ++i) hit += membership(m, t + i, px, py, &boundary);
            if (!boundary) { CHECK(hit == (px < 1.0 || py < 1.0)); ++checked; }
        }
        CHECK(checked > 890);
    }
    modelio_obj_triangles_free(again);
    again = t;
    count = 77;
    CHECK(modelio_obj_triangulate(m, sizeof(*t) * n, 100000, &again, &count) == MODELIO_OBJ_LIMIT);
    CHECK(again == t && count == 77);
    CHECK(modelio_obj_triangulate(m, 8192, 20, &again, &count) == MODELIO_OBJ_LIMIT);
    CHECK(again == t && count == 77);
    m->corners[11].normal = 99;
    CHECK(modelio_obj_triangulate(m, 8192, 100000, &again, &count) == MODELIO_OBJ_MALFORMED);
    CHECK(again == t && count == 77);
    m->corners[11] = saved[11];
    m->faces[1].first_corner = 5;
    CHECK(modelio_obj_triangulate(m, 8192, 100000, &again, &count) == MODELIO_OBJ_MALFORMED);
    CHECK(again == t && count == 77);
    modelio_obj_triangles_free(t);
    modelio_obj_free(m);
    return 1;
}

static int shape(const char *obj, modelio_obj_status expected, size_t expected_count)
{
    modelio_obj_mesh *m = NULL;
    modelio_obj_triangle sentinel, *t = &sentinel;
    size_t n = 99;
    CHECK(modelio_obj_decode(obj, strlen(obj), 8192, &m) == MODELIO_OBJ_OK);
    CHECK(modelio_obj_triangulate(m, 8192, 100000, &t, &n) == expected);
    if (expected == MODELIO_OBJ_OK) {
        CHECK(n == expected_count);
        modelio_obj_triangles_free(t);
    } else CHECK(t == &sentinel && n == 99);
    modelio_obj_free(m);
    return 1;
}

static int limits_and_planes(void)
{
    CHECK(shape("", MODELIO_OBJ_OK, 0));
    CHECK(shape("v 5 0 0\nv 5 3 0\nv 5 3 1\nv 5 1 1\nv 5 1 3\nv 5 0 3\nf 1 2 3 4 5 6\n", MODELIO_OBJ_OK, 4));
    CHECK(shape("v 0 0 0\nv 1 1 0\nv 1 1 1\nv 0 0 1\nf 1 2 3 4\n", MODELIO_OBJ_OK, 2));
    CHECK(shape("v -1e30 0 0\nv 1e30 0 0\nv 0 1e30 0\nf 1 2 3\n", MODELIO_OBJ_OK, 1));
    CHECK(shape("v 0 0 0\nv 1e-30 0 0\nv 0 1e-30 0\nf 1 2 3\n", MODELIO_OBJ_OK, 1));
    CHECK(shape("v 0 0 0\nv 1 0 0\nv 1 1 1\nv 0 1 0\nf 1 2 3 4\n", MODELIO_OBJ_UNSUPPORTED, 0));
    CHECK(shape("v 0 0 0\nv 1 0 0 2\nv 1 1 0\nf 1 2 3\n", MODELIO_OBJ_UNSUPPORTED, 0));
    CHECK(shape("v 0 0 0\nv 3 3 0\nv 0 3 0\nv 2 0 0\nf 1 2 3 4\n", MODELIO_OBJ_MALFORMED, 0));
    CHECK(shape("v 0 0 0\nv 1 0 0\nv 2 0 0\nv 2 1 0\nv 0 1 0\nf 1 2 3 4 5\n", MODELIO_OBJ_MALFORMED, 0));
    CHECK(shape("v 0 0 0\nv 1 0 0\nv 1 1 0\nf 1 2 2 3\n", MODELIO_OBJ_MALFORMED, 0));
    return 1;
}

int main(void)
{
    if (!concave() || !limits_and_planes()) return 1;
    puts("OBJ triangulation concave CW/CCW, area and 1800-point coverage, provenance, planes and rollback: PASS");
    return 0;
}
