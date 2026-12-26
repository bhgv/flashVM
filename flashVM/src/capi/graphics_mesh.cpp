/* Copyright (c) 2026 bhgv
 * EN: Bounded Graphics triangle geometry and UV/UVT math, shared across VMs.
 * RU: Ограниченная геометрия Graphics и математика UV/UVT, общая для VM.
 */
#include "graphics_mesh_storage.hpp"
#include "graphics_mesh_internal.hpp"
#include "path_geometry_constants.h"
#include <new>
#include <cmath>

namespace
{
/* EN: Local storage remains private until the complete model validates.
 * RU: Локальное хранилище закрыто до проверки всей модели. */
struct OwnedMesh
{
    FVM_GraphicsMesh *value;
    OwnedMesh() : value(0) {}
    ~OwnedMesh() { fvm_graphics_mesh_destroy(value); }
private:
    OwnedMesh(const OwnedMesh &);
    OwnedMesh &operator=(const OwnedMesh &);
};

struct OwnedPath
{
    FVM_Path *value;
    OwnedPath() : value(0) {}
    ~OwnedPath() { fvm_path_destroy(value); }
private:
    OwnedPath(const OwnedPath &);
    OwnedPath &operator=(const OwnedPath &);
};

bool bounded(double x)
{
    return std::fabs(x) <= FVM_PATH_GEOMETRY_MAX_COORDINATE;
}


/* EN: Copy one vertex from the already validated input.
 * RU: Скопировать вершину из уже проверенного ввода. */
FVM_GraphicsMeshVertex vertex(const double *xy, const double *uvt,
                               unsigned int components, size_t i)
{
    FVM_GraphicsMeshVertex result;
    result.x = xy[2 * i];
    result.y = xy[2 * i + 1];
    result.u = components ? uvt[components * i] : 0;
    result.v = components ? uvt[components * i + 1] : 0;
    result.t = components == 3 ? uvt[components * i + 2] : 1;
    result.index = static_cast<unsigned long>(i);
    return result;
}
}


/* EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" FVM_Result fvm_graphics_mesh_build(const double *vertices, size_t coordinate_count,
                                               const long *indices, size_t index_count,
                                               const double *uvt, size_t uvt_count,
                                               unsigned int culling, unsigned int swf_version,
                                               FVM_GraphicsMesh **out)
try
{
    if (!out || (!vertices && coordinate_count) || (!indices && index_count) ||
        (!uvt && uvt_count) || coordinate_count % 2 ||
        coordinate_count / 2 > FVM_GRAPHICS_MESH_MAX_VERTICES ||
        culling > FVM_GRAPHICS_MESH_CULL_NEGATIVE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (swf_version < 10)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t vertices_count = coordinate_count / 2;
    const size_t corners = indices ? index_count : vertices_count;
    if (corners % 3 || corners / 3 > FVM_GRAPHICS_MESH_MAX_TRIANGLES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int components = 0;
    if (uvt && vertices_count)
    {
        if (uvt_count == vertices_count * 2)
        {
            components = 2;
        }
        else if (uvt_count == vertices_count * 3)
        {
            components = 3;
        }
        else
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else if (uvt_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < coordinate_count; ++i)
    {
        if (!bounded(vertices[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (size_t i = 0; i < uvt_count; ++i)
    {
        /* EN: Require positive perspective weights at this numeric boundary.
         * RU: Требовать положительные веса перспективы на этой границе API. */
        if (!bounded(uvt[i]) || (components == 3 && i % 3 == 2 && !(uvt[i] > 0)))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (indices)
    {
        for (size_t i = 0; i < index_count; ++i)
        {
            if (indices[i] < 0 || static_cast<unsigned long>(indices[i]) >= vertices_count)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }

    OwnedMesh destination;
    destination.value = new FVM_GraphicsMesh;
    destination.value->triangles.reserve(corners / 3);
    for (size_t i = 0; i < corners; i += 3)
    {
        FVM_GraphicsMeshTriangle triangle;
        for (unsigned int j = 0; j < 3; ++j)
        {
            const size_t k = indices ? static_cast<size_t>(indices[i + j]) : i + j;
            triangle.vertices[j] = vertex(vertices, uvt, components, k);
        }
        const FVM_GraphicsMeshVertex &end = triangle.vertices[2];
        triangle.area2 = fvm_graphics_mesh_edge(triangle.vertices[0], triangle.vertices[1], end.x, end.y);
        if (!triangle.area2 ||
            (culling == FVM_GRAPHICS_MESH_CULL_POSITIVE && triangle.area2 > 0) ||
            (culling == FVM_GRAPHICS_MESH_CULL_NEGATIVE && triangle.area2 < 0))
        {
            continue;
        }
        triangle.source_triangle = static_cast<unsigned long>(i / 3);
        triangle.uv_components = components;
        destination.value->triangles.push_back(triangle);
    }
    *out = destination.value;
    destination.value = 0;
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}


/* EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" void fvm_graphics_mesh_destroy(FVM_GraphicsMesh *mesh)
{
    delete mesh;
}

extern "C" size_t fvm_graphics_mesh_count(const FVM_GraphicsMesh *mesh)
{
    return mesh ? mesh->triangles.size() : 0;
}

extern "C" FVM_Result fvm_graphics_mesh_get(const FVM_GraphicsMesh *mesh, size_t triangle,
                                             FVM_GraphicsMeshTriangle *out)
{
    if (!mesh || !out || triangle >= mesh->triangles.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = mesh->triangles[triangle];
    return FVM_OK;
}


/* EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" FVM_Result fvm_graphics_mesh_sample(const FVM_GraphicsMesh *mesh, size_t triangle,
                                                double x, double y, FVM_GraphicsMeshSample *out)
{
    if (!mesh || !out || triangle >= mesh->triangles.size() || !bounded(x) || !bounded(y))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_graphics_mesh_evaluate_triangle(mesh->triangles[triangle], x, y, false, true, *out);
}


/* EN/RU: See graphics_mesh_internal.hpp. / См. graphics_mesh_internal.hpp. */
FVM_Result fvm_graphics_mesh_evaluate_triangle(const FVM_GraphicsMeshTriangle &shape,
    double x, double y, bool top_left, bool interpolate, FVM_GraphicsMeshSample &out)
{
    const FVM_GraphicsMeshVertex *v = shape.vertices;
    double edges[3];
    FVM_GraphicsMeshSample sample = {};
    for (unsigned int i = 0; i < 3; ++i)
    {
        const FVM_GraphicsMeshVertex &a = v[(i + 1) % 3];
        const FVM_GraphicsMeshVertex &b = v[(i + 2) % 3];
        const bool reversed = shape.area2 < 0;
        const double edge = fvm_graphics_mesh_edge(a, b, x, y);
        edges[i] = reversed ? -edge : edge;
        if (edges[i] < 0)
        {
            out = sample;
            return FVM_OK;
        }
        if (top_left && edges[i] == 0)
        {
            /* EN: For negative winding reverse only the edge direction.
             * RU: Для отрицательного обхода развернуть лишь направление ребра. */
            const FVM_GraphicsMeshVertex &first = reversed ? b : a;
            const FVM_GraphicsMeshVertex &last = reversed ? a : b;
            if (!(last.y < first.y || (last.y == first.y && last.x > first.x)))
            {
                out = sample;
                return FVM_OK;
            }
        }
    }
    if (!interpolate)
    {
        sample.inside = 1;
        out = sample;
        return FVM_OK;
    }
    /* EN: Normalize edge magnitudes by their sum, avoiding division by a
     * tiny or rounded signed area; preserve positive weights for both windings.
     * RU: Нормировать модули рёбер по их сумме, не делить на малую или
     * округлённую площадь; веса положительны при обоих обходах. */
    const double total = std::fabs(edges[0]) + std::fabs(edges[1]) + std::fabs(edges[2]);
    if (!(total > 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < 3; ++i)
    {
        sample.weights[i] = std::fabs(edges[i]) / total;
        sample.t += sample.weights[i] * v[i].t;
        sample.u += sample.weights[i] * v[i].t * v[i].u;
        sample.v += sample.weights[i] * v[i].t * v[i].v;
    }
    if (!(sample.t > 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    sample.u /= sample.t;
    sample.v /= sample.t;
    /* EN: Roundoff is allowed at bounds; reject non-finite arithmetic.
     * RU: Допуск округления на границах; отклонить неконечную арифметику. */
    if (!(std::fabs(sample.u) <= 2 * FVM_PATH_GEOMETRY_MAX_COORDINATE &&
          std::fabs(sample.v) <= 2 * FVM_PATH_GEOMETRY_MAX_COORDINATE))
    {
        return FVM_INVALID_ARGUMENT;
    }
    sample.inside = 1;
    out = sample;
    return FVM_OK;
}


/* EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" FVM_Result fvm_graphics_mesh_outline(const FVM_GraphicsMesh *mesh, FVM_Path **out)
try
{
    if (!mesh || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnedPath path;
    FVM_Result result = fvm_path_create(&path.value);
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t i = 0; i < mesh->triangles.size(); ++i)
    {
        const FVM_GraphicsMeshTriangle &triangle = mesh->triangles[i];
        /* EN: A solid union needs equal winding even for reversed input triangles.
         * RU: Одноцветное объединение требует одинакового обхода даже при обратном входе. */
        const unsigned int order[] = {0, triangle.area2 > 0 ? 1U : 2U,
            triangle.area2 > 0 ? 2U : 1U};
        for (unsigned int j = 0; j < 4; ++j)
        {
            FVM_PathCommand command = {};
            command.verb = j == 0 ? FVM_PATH_MOVE : j == 3 ? FVM_PATH_CLOSE : FVM_PATH_LINE;
            if (j != 3)
            {
                command.x[0] = triangle.vertices[order[j]].x;
                command.y[0] = triangle.vertices[order[j]].y;
            }
            result = fvm_path_add(path.value, &command);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    *out = path.value;
    path.value = 0;
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}


/* EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" FVM_Result fvm_graphics_mesh_copy_affine(const FVM_GraphicsMesh *mesh,
                                                      const FVM_Affine *matrix,
                                                      FVM_GraphicsMesh **out)
try
{
    if (!mesh || !matrix || !out || !bounded(matrix->xx) || !bounded(matrix->xy) ||
        !bounded(matrix->yx) || !bounded(matrix->yy) || !bounded(matrix->x0) || !bounded(matrix->y0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnedMesh copy;
    copy.value = new FVM_GraphicsMesh;
    copy.value->triangles.reserve(mesh->triangles.size());
    for (size_t i = 0; i < mesh->triangles.size(); ++i)
    {
        FVM_GraphicsMeshTriangle triangle = mesh->triangles[i];
        for (unsigned int j = 0; j < 3; ++j)
        {
            FVM_GraphicsMeshVertex &v = triangle.vertices[j];
            const double x = matrix->xx * v.x + matrix->xy * v.y + matrix->x0;
            const double y = matrix->yx * v.x + matrix->yy * v.y + matrix->y0;
            if (!bounded(x) || !bounded(y))
            {
                return FVM_INVALID_ARGUMENT;
            }
            v.x = x;
            v.y = y;
        }
        const FVM_GraphicsMeshVertex &last = triangle.vertices[2];
        triangle.area2 = fvm_graphics_mesh_edge(triangle.vertices[0], triangle.vertices[1], last.x, last.y);
        if (triangle.area2)
        {
            copy.value->triangles.push_back(triangle);
        }
    }
    *out = copy.value;
    copy.value = 0;
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
