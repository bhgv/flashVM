/* Copyright (c) 2026 bhgv
 * EN: Bake one static glTF primitive instance through a checked affine matrix.
 * RU: Преобразовать экземпляр статического примитива glTF affine-матрицей.
 */
#include "modelio/gltf.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>


/* EN: Check sizes before allocating or walking any caller-owned arrays.
 * RU: Проверить размеры до выделения и обхода массивов вызывающего. */
static modelio_glb_status reserve(const modelio_gltf_mesh *source, size_t max_bytes)
{
    size_t vertices;
    if (!source->vertex_count || !source->index_count || source->index_count % 3 ||
        !source->vertices || !source->indices || source->has_normals > 1 ||
        source->has_texcoords > 1 || source->has_material > 1) {
        return MODELIO_GLB_MALFORMED;
    }
    if (max_bytes < sizeof(*source) ||
        source->vertex_count > (max_bytes-sizeof(*source))/sizeof(*source->vertices)) {
        return MODELIO_GLB_LIMIT;
    }
    vertices = source->vertex_count*sizeof(*source->vertices);
    if (source->index_count > (max_bytes-sizeof(*source)-vertices)/sizeof(*source->indices)) {
        return MODELIO_GLB_LIMIT;
    }
    return MODELIO_GLB_OK;
}


/* EN: Cofactor columns are cross products of the other basis columns.
 * Use double intermediates; determinant sign selects face orientation.
 * RU: Столбцы кофакторов — векторные произведения других столбцов.
 * Промежуточные double; знак определителя выбирает ориентацию граней. */
static modelio_glb_status basis(const float matrix[16], double cofactor[9], int *reflection)
{
    size_t i, col;
    double determinant;
    for (i = 0; i < 16; ++i) {
        if (!isfinite(matrix[i])) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    if (matrix[3] != 0 || matrix[7] != 0 || matrix[11] != 0 || matrix[15] != 1) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    for (col = 0; col < 3; ++col) {
        const float *u = matrix+4*((col+1)%3);
        const float *v = matrix+4*((col+2)%3);
        cofactor[col*3] = (double)u[1]*v[2]-(double)u[2]*v[1];
        cofactor[col*3+1] = (double)u[2]*v[0]-(double)u[0]*v[2];
        cofactor[col*3+2] = (double)u[0]*v[1]-(double)u[1]*v[0];
    }
    determinant = matrix[0]*cofactor[0]+matrix[1]*cofactor[1]+matrix[2]*cofactor[2];
    if (!isfinite(determinant) || determinant == 0) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    *reflection = determinant < 0;
    return MODELIO_GLB_OK;
}


/* EN: Transform one vertex; normal uses sign(det)*cofactor then normalized,
 * equivalent to inverse-transpose without division by a tiny determinant.
 * RU: Преобразовать вершину; нормаль — sign(det)*cofactor с нормированием,
 * то есть обратная транспонированная без деления на малый определитель. */
static int vertex(const modelio_gltf_mesh *source, const modelio_gltf_vertex *input,
    const float matrix[16], const double cofactor[9], int reflection, modelio_gltf_vertex *out)
{
    double n[3], norm;
    size_t i;
    for (i = 0; i < 3; ++i) {
        if (!isfinite(input->position[i]) || (source->has_normals && !isfinite(input->normal[i]))) {
            return 0;
        }
    }
    for (i = 0; i < 3; ++i) {
        const double value = (double)matrix[i]*input->position[0]+(double)matrix[4+i]*input->position[1]+
            (double)matrix[8+i]*input->position[2]+matrix[12+i];
        if (!isfinite(value) || value > FLT_MAX || value < -FLT_MAX) {
            return 0;
        }
        out->position[i] = (float)value;
        n[i] = source->has_normals ? cofactor[i]*input->normal[0]+cofactor[3+i]*input->normal[1]+
            cofactor[6+i]*input->normal[2] : 0;
    }
    if (source->has_normals) {
        norm = sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if (!isfinite(norm) || norm == 0) {
            return 0;
        }
        for (i = 0; i < 3; ++i) {
            out->normal[i] = (float)((reflection ? -n[i] : n[i])/norm);
        }
    }
    if (source->has_texcoords) {
        for (i = 0; i < 2; ++i) {
            if (!isfinite(input->texcoord[i])) {
                return 0;
            }
            out->texcoord[i] = input->texcoord[i];
        }
    }
    return 1;
}


/* EN/RU: Public contract / Открытый договор — modelio/gltf.h. */
modelio_glb_status modelio_gltf_bake_mesh(const modelio_gltf_mesh *source,
    const float matrix[16], size_t max_bytes, modelio_gltf_mesh **out)
{
    modelio_glb_status status;
    double cofactor[9];
    int reflection;
    modelio_gltf_mesh *mesh;
    size_t i;
    if (!source || !matrix || !out) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = reserve(source,max_bytes);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    status = basis(matrix,cofactor,&reflection);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    for (i = 0; i < source->index_count; ++i) {
        if (source->indices[i] >= source->vertex_count) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    mesh = (modelio_gltf_mesh *)calloc(1,sizeof(*mesh));
    if (!mesh) {
        return MODELIO_GLB_MEMORY;
    }
    mesh->vertices = (modelio_gltf_vertex *)calloc(source->vertex_count,sizeof(*mesh->vertices));
    mesh->indices = (size_t *)malloc(source->index_count*sizeof(*mesh->indices));
    if (!mesh->vertices || !mesh->indices) {
        modelio_gltf_free(mesh);
        return MODELIO_GLB_MEMORY;
    }
    mesh->vertex_count = source->vertex_count;
    mesh->index_count = source->index_count;
    mesh->has_normals = source->has_normals;
    mesh->has_texcoords = source->has_texcoords;
    mesh->has_material = source->has_material;
    mesh->material_index = source->has_material ? source->material_index : 0;
    for (i = 0; i < mesh->vertex_count; ++i) {
        if (!vertex(source,source->vertices+i,matrix,cofactor,reflection,mesh->vertices+i)) {
            modelio_gltf_free(mesh);
            return MODELIO_GLB_MALFORMED;
        }
    }
    for (i = 0; i < mesh->index_count; i += 3) {
        mesh->indices[i] = source->indices[i];
        mesh->indices[i+1] = source->indices[i+(reflection ? 2 : 1)];
        mesh->indices[i+2] = source->indices[i+(reflection ? 1 : 2)];
    }
    *out = mesh;
    return MODELIO_GLB_OK;
}
