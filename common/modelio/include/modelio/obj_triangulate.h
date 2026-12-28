/* Copyright (c) 2026 bhgv
 * EN: Bounded polygon-to-triangle conversion; borrows indexed OBJ meshes.
 * RU: Ограниченная триангуляция; заимствует индексированные сетки OBJ.
 */
#ifndef MODELIO_OBJ_TRIANGULATE_H
#define MODELIO_OBJ_TRIANGULATE_H
#include "modelio/obj.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Triangle keeps original corner indices and source face metadata.
 * RU: Треугольник хранит исходные номера углов и грани для метаданных. */
typedef struct modelio_obj_triangle {
    size_t face;      /* Source polygon / Исходная грань. */
    size_t corner[3]; /* Indices into mesh->corners, in source winding / Углы исходного обхода. */
} modelio_obj_triangle;


/* EN: Triangulate simple planar faces with XYZ or W=1, preserving winding and
 * independent position/UV/normal indices. max_bytes covers output + largest
 * face's scratch; max_work bounds traversal and geometric predicates.
 * Input remains borrowed; distinct outputs change only on complete success.
 * RU: Триангулировать простые плоские грани XYZ либо W=1, сохраняя обход
 * и независимые индексы. max_bytes включает выход и рабочую память
 * крупнейшей грани; max_work ограничивает обход и геометрические проверки.
 * Вход заимствован; два раздельных выхода меняются лишь при полном успехе. */
modelio_obj_status modelio_obj_triangulate(const modelio_obj_mesh *mesh,
    size_t max_bytes, size_t max_work, modelio_obj_triangle **out, size_t *out_count);


/* EN: Free a successful triangle result, including NULL for an empty mesh.
 * RU: Освободить успешный результат, включая NULL для пустой сетки. */
void modelio_obj_triangles_free(modelio_obj_triangle *triangles);

#ifdef __cplusplus
}
#endif
#endif
