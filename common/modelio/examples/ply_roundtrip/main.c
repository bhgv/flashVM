/* Copyright (c) 2026 bhgv
 * EN: Decode editable PLY and exchange binary bytes without a GPU.
 * RU: Прочитать редактируемый PLY и обменяться binary без GPU.
 */
#include "modelio/ply.h"
#include <stdio.h>

/* EN: Original triangle with independent face attributes and colored edge.
 * RU: Оригинальный треугольник с атрибутами грани и цветным ребром. */
static const char triangle[] =
    "ply\nformat ascii 1.0\nelement vertex 3\n"
    "property float x\nproperty float y\nproperty float z\n"
    "property uchar red\nproperty uchar green\nproperty uchar blue\n"
    "property float s\nproperty float t\n"
    "element face 1\nproperty list uchar int vertex_indices\nproperty list uchar float texcoord\n" /* Polygon UV / UV углов. */
    "property float nx\nproperty float ny\nproperty float nz\n" /* Face normal / Нормаль грани. */
    "property uchar red\nproperty uchar green\nproperty uchar blue\nproperty uchar alpha\n" /* Face RGBA / RGBA грани. */
    "element edge 1\nproperty int vertex1\nproperty int vertex2\n" /* Explicit edge / Явное ребро. */
    "property uchar red\nproperty uchar green\nproperty uchar blue\nend_header\n" /* Independent RGB / Свой RGB. */
    "0 0 0 255 0 0 0 0\n1 0 0 0 255 0 1 0\n0 1 0 0 0 255 0 1\n3 0 1 2 6 0 0 2 0 0 2 0 0 2 90 80 70 60\n" /* Three vertices, one face / Три вершины, грань. */
    "2 0 12 34 56\n"; /* Edge 2 to 0 with independent color / Ребро 2 к 0. */


/* EN: Transfer owned results and release them at all exits.
 * RU: Передать собственные результаты и освободить при любом выходе. */
int main(void)
{
    modelio_ply_mesh *source = NULL, *copy = NULL;
    void *bytes = NULL;
    size_t size = 0;
    int result = 1;
    const size_t budget = 8192; /* Host cap / Лимит хоста. */
    if (modelio_ply_decode(triangle, sizeof(triangle)-1, budget, &source) == MODELIO_PLY_OK &&
        modelio_ply_encode(source, MODELIO_PLY_BINARY_BE, budget, &bytes, &size) == MODELIO_PLY_OK &&
        modelio_ply_decode(bytes, size, budget, &copy) == MODELIO_PLY_OK) {
        printf("PLY vertices=%lu polygons=%lu bytes=%lu first red=%u\n",
            (unsigned long)copy->vertex_count, (unsigned long)copy->face_count,
            (unsigned long)size, (unsigned)copy->vertices[0].rgba[0]);
        if (copy->vertex_count == 3 && copy->face_count == 1 &&
            copy->indices[2] == 2 && copy->vertices[0].rgba[0] == 255 &&
            (copy->attributes & (MODELIO_PLY_UV | MODELIO_PLY_CORNER_UV)) ==
                (MODELIO_PLY_UV | MODELIO_PLY_CORNER_UV) &&
            copy->vertices[1].uv[0] == 1 && copy->corner_uv[2] == 2 && /* Independent UV / Независимые UV. */
            (copy->attributes & (MODELIO_PLY_FACE_NORMALS | MODELIO_PLY_FACE_RGB | MODELIO_PLY_FACE_ALPHA)) ==
                (MODELIO_PLY_FACE_NORMALS | MODELIO_PLY_FACE_RGB | MODELIO_PLY_FACE_ALPHA) &&
            copy->faces[0].normal[2] == 2 && copy->faces[0].rgba[0] == 90 && /* Independent face / Своя грань. */
            copy->faces[0].rgba[1] == 80 && copy->faces[0].rgba[2] == 70 && copy->faces[0].rgba[3] == 60 &&
            copy->edge_count == 1 && (copy->attributes & MODELIO_PLY_EDGE_RGB) && /* Explicit edge / Явное ребро. */
            copy->edges[0].vertex[0] == 2 && copy->edges[0].vertex[1] == 0 && /* Preserve order / Сохранить порядок. */
            copy->edges[0].rgba[0] == 12 && copy->edges[0].rgba[1] == 34 && /* Independent color / Свой цвет. */
            copy->edges[0].rgba[2] == 56 && copy->edges[0].rgba[3] == 255) { /* Default alpha / Alpha по умолчанию. */
            printf("PLY vertex U=%g corner U=%g\n", (double)copy->vertices[1].uv[0],
                   (double)copy->corner_uv[2]);
            printf("PLY edge %lu -> %lu RGBA=%u %u %u %u\n", /* Report independent edge / Печать ребра. */
                   (unsigned long)copy->edges[0].vertex[0], (unsigned long)copy->edges[0].vertex[1], /* Endpoints / Концы. */
                   (unsigned)copy->edges[0].rgba[0], (unsigned)copy->edges[0].rgba[1], /* Red, green / Красный, зелёный. */
                   (unsigned)copy->edges[0].rgba[2], (unsigned)copy->edges[0].rgba[3]); /* Blue, alpha / Синий, alpha. */
            printf("PLY face Nz=%g RGBA=%u %u %u %u\n", /* Face attributes / Атрибуты грани. */
                   (double)copy->faces[0].normal[2], (unsigned)copy->faces[0].rgba[0],
                   (unsigned)copy->faces[0].rgba[1], (unsigned)copy->faces[0].rgba[2],
                   (unsigned)copy->faces[0].rgba[3]);
            result = 0;
        }
    }
    modelio_ply_free(copy);
    modelio_ply_free_bytes(bytes);
    modelio_ply_free(source);
    return result;
}
