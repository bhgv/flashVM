/* Copyright (c) 2026 bhgv
 * EN: Decode editable PLY and exchange binary bytes without a GPU.
 * RU: Прочитать редактируемый PLY и обменяться binary без GPU.
 */
#include "modelio/ply.h"
#include <stdio.h>

/* EN: Original colored triangle / RU: Оригинальный цветной треугольник. */
static const char triangle[] =
    "ply\nformat ascii 1.0\nelement vertex 3\n"
    "property float x\nproperty float y\nproperty float z\n"
    "property uchar red\nproperty uchar green\nproperty uchar blue\n"
    "property float s\nproperty float t\n"
    "element face 1\nproperty list uchar int vertex_indices\nproperty list uchar float texcoord\nend_header\n"
    "0 0 0 255 0 0 0 0\n1 0 0 0 255 0 1 0\n0 1 0 0 0 255 0 1\n3 0 1 2 6 0 0 2 0 0 2\n";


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
            copy->vertices[1].uv[0] == 1 && copy->corner_uv[2] == 2) {
            printf("PLY vertex U=%g corner U=%g\n", (double)copy->vertices[1].uv[0],
                   (double)copy->corner_uv[2]);
            result = 0;
        }
    }
    modelio_ply_free(copy);
    modelio_ply_free_bytes(bytes);
    modelio_ply_free(source);
    return result;
}
