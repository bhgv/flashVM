/* Copyright (c) 2026 bhgv
 * EN: Homogeneous Sutherland-Hodgman clipping before perspective division.
 * RU: Однородное отсечение Сазерленда–Ходжмана до перспективного деления.
 */
#include "graphics_draw_private.h"


/* EN: Signed inward clip-plane distance; nonnegative is visible.
 * Plane order left/right, bottom/top, near z=0, far z=w.
 * RU: Знаковое расстояние внутрь; неотрицательное видно.
 * Порядок: слева/справа, снизу/сверху, ближняя z=0, дальняя z=w. */
static double distance(const FvmDrawVertex *vertex, unsigned int plane)
{
    const double *p = vertex->position;
    switch (plane)
    {
    case 0:
        return p[3] + p[0];
    case 1:
        return p[3] - p[0];
    case 2:
        return p[3] + p[1];
    case 3:
        return p[3] - p[1];
    case 4:
        return p[2];
    default:
        return p[3] - p[2];
    }
}


/* EN: Add a clip-space intersection with linearly interpolated varyings.
 * Opposite signed distances guarantee a nonzero denominator.
 * RU: Добавить пересечение в clip-пространстве с линейным varying.
 * Противоположные знаки гарантируют ненулевой знаменатель. */
static void intersection(FvmDrawVertex *out, const FvmDrawVertex *a,
    const FvmDrawVertex *b, double da, double db)
{
    unsigned int reg;
    unsigned int lane;
    const double t = da / (da - db);
    for (lane = 0; lane < FVM_DRAW_VERTEX_LANES; ++lane)
    {
        out->position[lane] = a->position[lane] + t * (b->position[lane] - a->position[lane]);
    }
    for (reg = 0; reg < FVM_GRAPHICS_AGAL2_VARYINGS; ++reg)
    {
        for (lane = 0; lane < FVM_DRAW_VERTEX_LANES; ++lane)
        {
            out->varying[reg][lane] = a->varying[reg][lane] + t *
                (b->varying[reg][lane] - a->varying[reg][lane]);
        }
    }
}


/* EN: Clip one polygon against one plane; output is bounded and independent.
 * Return exact output count or UNSUPPORTED if numerical degeneracy exceeds bound.
 * RU: Отсечь многоугольник одной плоскостью; выход ограничен и независим.
 * Вернуть число вершин или UNSUPPORTED при превышении предела. */
static FVM_Result clip_plane(const FvmDrawVertex *in, unsigned int count,
    unsigned int plane, FvmDrawVertex *out, unsigned int *out_count)
{
    unsigned int i;
    unsigned int n = 0;
    const FvmDrawVertex *previous = in + count - 1U;
    double dp = distance(previous, plane);
    for (i = 0; i < count; ++i)
    {
        const FvmDrawVertex *current = in + i;
        double dc = distance(current, plane);
        /* EN: A boundary endpoint itself is sufficient, avoid duplicate intersections.
         * RU: Граничной вершины достаточно, не дублировать пересечения. */
        if ((dp < 0 && dc > 0) || (dp > 0 && dc < 0))
        {
            if (n == FVM_DRAW_CLIP_VERTICES)
            {
                return FVM_UNSUPPORTED;
            }
            intersection(out + n, previous, current, dp, dc);
            ++n;
        }
        if (dc >= 0)
        {
            if (n == FVM_DRAW_CLIP_VERTICES)
            {
                return FVM_UNSUPPORTED;
            }
            out[n++] = *current;
        }
        previous = current;
        dp = dc;
    }
    *out_count = n;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_clipped(FvmDrawTarget *target, const FVM_GraphicsShaderOutputs2 *vertices)
{
    FvmDrawVertex polygons[2][FVM_DRAW_CLIP_VERTICES];
    unsigned int n = FVM_DRAW_TRIANGLE_VERTICES;
    unsigned int i;
    unsigned int lane;
    unsigned int reg;
    unsigned int plane;
    unsigned int active = 0;
    FVM_Result result;
    for (i = 0; i < n; ++i)
    {
        for (lane = 0; lane < FVM_DRAW_VERTEX_LANES; ++lane)
        {
            polygons[0][i].position[lane] = vertices[i].output[lane];
        }
        for (reg = 0; reg < FVM_GRAPHICS_AGAL2_VARYINGS; ++reg)
        {
            for (lane = 0; lane < FVM_DRAW_VERTEX_LANES; ++lane)
            {
                polygons[0][i].varying[reg][lane] = vertices[i].varyings[reg][lane];
            }
        }
    }
    for (plane = 0; plane < FVM_DRAW_CLIP_PLANES && n >= FVM_DRAW_TRIANGLE_VERTICES; ++plane)
    {
        result = clip_plane(polygons[active], n, plane, polygons[1U - active], &n);
        if (result != FVM_OK)
        {
            return result;
        }
        active = 1U - active;
    }
    for (i = 1; i + 1U < n; ++i)
    {
        result = fvm_draw_raster(target, polygons[active], polygons[active] + i, polygons[active] + i + 1U);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
