/* Copyright (c) 2026 bhgv
 * EN: Deterministic bounded ear clipping of simple planar OBJ faces.
 * RU: Детерминированное ограниченное отсечение ушей плоских граней OBJ.
 */
#include "modelio/obj_triangulate.h"
#include <math.h>
#include <stdlib.h>


#define OBJ_TRI_PLANE_TOL 1e-6 /* Relative distance tolerance / Относительный допуск плоскости. */
#define OBJ_TRI_AREA_TOL 1e-12 /* Normalized signed area tolerance / Допуск площади. */


/* EN: Normalized face point and a circular ring of surviving corners.
 * RU: Нормированная точка грани и кольцо оставшихся углов. */
typedef struct Point {
    double x, y, z; /* XYZ, then projected XY / XYZ, затем проекция XY. */
    size_t prev, next; /* Ring neighbors / Соседи кольца. */
} Point;


/* EN: Charge one predicate/traversal before executing it.
 * RU: Списать единицу проверки/обхода до выполнения. */
static int charge(size_t *remaining)
{
    if (!*remaining) return 0;
    --*remaining;
    return 1;
}


/* EN: Signed projected double area; positive for counterclockwise order.
 * RU: Знаковая удвоенная площадь; положительна против часовой. */
static double side(const Point *a, const Point *b, const Point *c)
{
    return (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
}


/* EN: Check projected point on a segment, including endpoints.
 * RU: Проверить точку на отрезке, включая концы. */
static int on_segment(const Point *a, const Point *b, const Point *p)
{
    return p->x >= fmin(a->x, b->x) - OBJ_TRI_AREA_TOL &&
        p->x <= fmax(a->x, b->x) + OBJ_TRI_AREA_TOL &&
        p->y >= fmin(a->y, b->y) - OBJ_TRI_AREA_TOL &&
        p->y <= fmax(a->y, b->y) + OBJ_TRI_AREA_TOL;
}


/* EN: Treat touching or crossing non-adjacent edges as non-simple.
 * RU: Считать касание или пересечение несоседних рёбер непростым контуром. */
static int intersects(const Point *a, const Point *b, const Point *c, const Point *d)
{
    double ab_c = side(a, b, c), ab_d = side(a, b, d);
    double cd_a = side(c, d, a), cd_b = side(c, d, b);
    if (((ab_c > OBJ_TRI_AREA_TOL && ab_d < -OBJ_TRI_AREA_TOL) ||
         (ab_d > OBJ_TRI_AREA_TOL && ab_c < -OBJ_TRI_AREA_TOL)) &&
        ((cd_a > OBJ_TRI_AREA_TOL && cd_b < -OBJ_TRI_AREA_TOL) ||
         (cd_b > OBJ_TRI_AREA_TOL && cd_a < -OBJ_TRI_AREA_TOL))) return 1;
    return (fabs(ab_c) <= OBJ_TRI_AREA_TOL && on_segment(a, b, c)) ||
        (fabs(ab_d) <= OBJ_TRI_AREA_TOL && on_segment(a, b, d)) ||
        (fabs(cd_a) <= OBJ_TRI_AREA_TOL && on_segment(c, d, a)) ||
        (fabs(cd_b) <= OBJ_TRI_AREA_TOL && on_segment(c, d, b));
}


/* EN: Collect validated positions relative to first corner. Normalize by
 * largest displacement to make geometric tolerances independent of units.
 * RU: Собрать проверенные позиции относительно первого угла. Нормировать
 * по наибольшему смещению для независимых от единиц допусков. */
static modelio_obj_status points(const modelio_obj_mesh *m, const modelio_obj_face *face,
    Point *p, size_t *work)
{
    size_t i;
    double ox = 0, oy = 0, oz = 0, scale = 0;
    for (i = 0; i < face->corner_count; ++i) {
        const modelio_obj_corner *corner = m->corners + face->first_corner + i;
        const modelio_obj_position *pos;
        if (!charge(work)) return MODELIO_OBJ_LIMIT;
        if (corner->position >= m->position_count ||
            (corner->texcoord != MODELIO_OBJ_NO_INDEX && corner->texcoord >= m->texcoord_count) ||
            (corner->normal != MODELIO_OBJ_NO_INDEX && corner->normal >= m->normal_count)) return MODELIO_OBJ_MALFORMED;
        pos = m->positions + corner->position;
        if ((pos->components != 3 && pos->components != 4) ||
            !isfinite(pos->xyzw[0]) || !isfinite(pos->xyzw[1]) || !isfinite(pos->xyzw[2])) return MODELIO_OBJ_MALFORMED;
        if (pos->components == 4) {
            if (!isfinite(pos->xyzw[3])) return MODELIO_OBJ_MALFORMED;
            if (pos->xyzw[3] != 1.0f) return MODELIO_OBJ_UNSUPPORTED;
        }
        if (!i) {
            ox = pos->xyzw[0];
            oy = pos->xyzw[1];
            oz = pos->xyzw[2];
        }
        p[i].x = pos->xyzw[0] - ox;
        p[i].y = pos->xyzw[1] - oy;
        p[i].z = pos->xyzw[2] - oz;
        scale = fmax(scale, fmax(fabs(p[i].x), fmax(fabs(p[i].y), fabs(p[i].z))));
        p[i].prev = i ? i - 1 : face->corner_count - 1;
        p[i].next = i + 1 == face->corner_count ? 0 : i + 1;
    }
    if (!scale) return MODELIO_OBJ_MALFORMED;
    for (i = 0; i < face->corner_count; ++i) {
        if (!charge(work)) return MODELIO_OBJ_LIMIT;
        p[i].x /= scale;
        p[i].y /= scale;
        p[i].z /= scale;
    }
    return MODELIO_OBJ_OK;
}


/* EN: Compute the oriented area normal, check planarity, project onto its
 * dominant complementary plane without changing source winding.
 * RU: Вычислить нормаль ориентированной площади, проверить плоскость,
 * спроецировать на её доминирующую плоскость без смены обхода. */
static modelio_obj_status project(Point *p, size_t n, size_t *work, double *winding)
{
    double nx = 0, ny = 0, nz = 0, length, dominant;
    size_t i;
    unsigned axis;
    for (i = 0; i < n; ++i) {
        const Point *b = p + p[i].next;
        if (!charge(work)) return MODELIO_OBJ_LIMIT;
        nx += p[i].y * b->z - p[i].z * b->y;
        ny += p[i].z * b->x - p[i].x * b->z;
        nz += p[i].x * b->y - p[i].y * b->x;
    }
    length = sqrt(nx * nx + ny * ny + nz * nz);
    if (!(length > OBJ_TRI_AREA_TOL)) return MODELIO_OBJ_MALFORMED;
    axis = fabs(nx) >= fabs(ny) && fabs(nx) >= fabs(nz) ? 0 :
        fabs(ny) >= fabs(nz) ? 1 : 2;
    dominant = axis == 0 ? nx : axis == 1 ? ny : nz;
    *winding = dominant > 0 ? 1.0 : -1.0;
    for (i = 0; i < n; ++i) {
        double x = p[i].x, y = p[i].y, z = p[i].z;
        if (!charge(work)) return MODELIO_OBJ_LIMIT;
        if (fabs(nx * x + ny * y + nz * z) > OBJ_TRI_PLANE_TOL * length) return MODELIO_OBJ_UNSUPPORTED;
        if (axis == 0) {
            p[i].x = y;
            p[i].y = z;
        } else if (axis == 1) {
            p[i].x = z;
            p[i].y = x;
        }
    }
    return MODELIO_OBJ_OK;
}


/* EN: Reject degenerate turns and non-simple outlines before ear clipping.
 * RU: Отклонить вырожденные повороты и непростые контуры до отсечения. */
static modelio_obj_status simple(const Point *p, size_t n, size_t *work)
{
    size_t i, j;
    for (i = 0; i < n; ++i) {
        if (!charge(work)) return MODELIO_OBJ_LIMIT;
        if (fabs(side(p + p[i].prev, p + i, p + p[i].next)) <= OBJ_TRI_AREA_TOL) return MODELIO_OBJ_MALFORMED;
        for (j = i + 1; j < n; ++j) {
            if (!charge(work)) return MODELIO_OBJ_LIMIT;
            if (j == p[i].next || p[j].next == i) continue;
            if (intersects(p + i, p + p[i].next, p + j, p + p[j].next)) return MODELIO_OBJ_MALFORMED;
        }
    }
    return MODELIO_OBJ_OK;
}


/* EN: Test whether a point is in or on an oriented candidate ear.
 * RU: Проверить, находится ли точка внутри или на границе выбранного уха. */
static int inside(const Point *a, const Point *b, const Point *c, const Point *q, double winding)
{
    return side(a, b, q) * winding >= -OBJ_TRI_AREA_TOL &&
        side(b, c, q) * winding >= -OBJ_TRI_AREA_TOL &&
        side(c, a, q) * winding >= -OBJ_TRI_AREA_TOL;
}


/* EN: Emit an ear with original (not position) corner indices.
 * RU: Выдать ухо с исходными номерами углов, а не позиций. */
static void triangle(modelio_obj_triangle *out, size_t face, size_t base,
    size_t a, size_t b, size_t c)
{
    out->face = face;
    out->corner[0] = base + a;
    out->corner[1] = base + b;
    out->corner[2] = base + c;
}


/* EN: Walk the surviving ring. Clip only convex ears containing no other
 * vertex, including boundary points; retain local UV/normal seams.
 * RU: Обходить кольцо. Отсекать только выпуклые уши без чужих вершин,
 * включая точки границы; сохранять локальные швы UV/нормалей. */
static modelio_obj_status clip(Point *p, const modelio_obj_face *face, size_t face_index,
    size_t *work, double winding, modelio_obj_triangle *out)
{
    size_t remaining = face->corner_count, b = 0, emitted = 0, tried = 0;
    while (remaining > 3) {
        size_t a = p[b].prev, c = p[b].next, q;
        int ear;
        if (!charge(work)) return MODELIO_OBJ_LIMIT;
        ear = side(p + a, p + b, p + c) * winding > OBJ_TRI_AREA_TOL;
        for (q = p[c].next; ear && q != a; q = p[q].next) {
            if (!charge(work)) return MODELIO_OBJ_LIMIT;
            if (inside(p + a, p + b, p + c, p + q, winding)) ear = 0;
        }
        if (ear) {
            triangle(out + emitted++, face_index, face->first_corner, a, b, c);
            p[a].next = c;
            p[c].prev = a;
            --remaining;
            tried = 0;
        } else if (++tried >= remaining) return MODELIO_OBJ_MALFORMED;
        b = c;
    }
    if (!charge(work)) return MODELIO_OBJ_LIMIT;
    if (side(p + p[b].prev, p + b, p + p[b].next) * winding <= OBJ_TRI_AREA_TOL) return MODELIO_OBJ_MALFORMED;
    triangle(out + emitted, face_index, face->first_corner, p[b].prev, b, p[b].next);
    return MODELIO_OBJ_OK;
}


/* EN: Preflight contiguous face spans, safe result cardinality and peak
 * logical allocation. No geometry or output allocation before this passes.
 * RU: Проверить непрерывные диапазоны граней и пик логической памяти,
 * не выделяя память до успешной проверки. */
static modelio_obj_status preflight(const modelio_obj_mesh *m, size_t max_bytes,
    size_t *work, size_t *triangles, size_t *largest)
{
    size_t i, base = 0;
    for (i = 0; i < m->face_count; ++i) {
        const modelio_obj_face *f = m->faces + i;
        if (!charge(work)) return MODELIO_OBJ_LIMIT;
        if (f->first_corner != base || f->corner_count < 3 || f->corner_count > m->corner_count - base) return MODELIO_OBJ_MALFORMED;
        if (f->corner_count > *largest) *largest = f->corner_count;
        *triangles += f->corner_count - 2;
        base += f->corner_count;
    }
    if (base != m->corner_count) return MODELIO_OBJ_MALFORMED;
    if (*triangles > max_bytes / sizeof(modelio_obj_triangle)) return MODELIO_OBJ_LIMIT;
    if (*largest > (max_bytes - *triangles * sizeof(modelio_obj_triangle)) / sizeof(Point)) return MODELIO_OBJ_LIMIT;
    return MODELIO_OBJ_OK;
}


/* EN/RU: Contract/Договор — modelio/obj_triangulate.h. */
modelio_obj_status modelio_obj_triangulate(const modelio_obj_mesh *m,
    size_t max_bytes, size_t max_work, modelio_obj_triangle **out, size_t *out_count)
{
    modelio_obj_triangle *result = NULL;
    Point *scratch = NULL;
    size_t n = 0, largest = 0, i, offset = 0;
    modelio_obj_status status;
    if (!m || !out || !out_count || (m->position_count && !m->positions) ||
        (m->texcoord_count && !m->texcoords) || (m->normal_count && !m->normals) ||
        (m->corner_count && !m->corners) || (m->face_count && !m->faces)) return MODELIO_OBJ_ARGUMENT;
    status = preflight(m, max_bytes, &max_work, &n, &largest);
    if (status != MODELIO_OBJ_OK) return status;
    if (n) {
        result = malloc(n * sizeof(*result));
        scratch = malloc(largest * sizeof(*scratch));
        if (!result || !scratch) status = MODELIO_OBJ_MEMORY;
    }
    for (i = 0; status == MODELIO_OBJ_OK && i < m->face_count; ++i) {
        const modelio_obj_face *f = m->faces + i;
        double winding;
        status = points(m, f, scratch, &max_work);
        if (status == MODELIO_OBJ_OK) status = project(scratch, f->corner_count, &max_work, &winding);
        if (status == MODELIO_OBJ_OK) status = simple(scratch, f->corner_count, &max_work);
        if (status == MODELIO_OBJ_OK) status = clip(scratch, f, i, &max_work, winding, result + offset);
        offset += f->corner_count - 2;
    }
    free(scratch);
    if (status != MODELIO_OBJ_OK) {
        free(result);
        return status;
    }
    *out = result;
    *out_count = n;
    return MODELIO_OBJ_OK;
}


/* EN/RU: Contract/Договор — modelio/obj_triangulate.h. */
void modelio_obj_triangles_free(modelio_obj_triangle *triangles)
{
    free(triangles);
}
