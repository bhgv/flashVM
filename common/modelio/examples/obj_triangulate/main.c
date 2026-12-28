/* Copyright (c) 2026 bhgv
 * EN: Triangulate an original concave OBJ polygon with corner provenance.
 * RU: Триангулировать исходный вогнутый OBJ с сохранением углов.
 */
#include "modelio/obj_triangulate.h" /* Public mesh and triangle API / API сетки и треугольников. */
#include <stdio.h> /* Print source corner indices / Вывести номера исходных углов. */


/* EN: Decode once, triangulate with budgets, print and release both results.
 * RU: Прочитать, триангулировать с лимитами, вывести и освободить результаты. */
int main(void)
{ /* All objects are local host-owned / Всё локально принадлежит хосту. */
    static const char source[] = /* Original L-shaped face / Исходная Г-образная грань. */
        "v 0 0 0\nv 3 0 0\nv 3 1 0\nv 1 1 0\nv 1 3 0\nv 0 3 0\n" /* Six positions / Шесть позиций. */
        "o concave\nf 1 2 3 4 5 6\n"; /* One six-corner face / Одна грань из шести углов. */
    modelio_obj_mesh *mesh = NULL; /* Decode result / Результат чтения. */
    modelio_obj_triangle *triangles = NULL; /* Separate derived output / Производный результат. */
    size_t count = 0, i; /* Triangle count and iterator / Число и итератор. */
    if (modelio_obj_decode(source, sizeof(source) - 1, 8192, &mesh) != MODELIO_OBJ_OK) { /* Bound decode / Лимит чтения. */
        return 1; /* No owned output on failure / При ошибке нет результата. */
    } /* Mesh now owned by the caller / Теперь сетка принадлежит вызывающему. */
    if (modelio_obj_triangulate(mesh, 8192, 100000, &triangles, &count) != MODELIO_OBJ_OK) { /* Bound work and bytes / Лимит работы и памяти. */
        modelio_obj_free(mesh); /* Release the decoded mesh / Освободить сетку. */
        return 1; /* No triangle output on failure / При отказе нет треугольников. */
    } /* Both outputs now owned / Оба результата принадлежат вызывающему. */
    printf("OBJ: %zu polygons -> %zu triangles\n", mesh->face_count, count); /* The original is unchanged / Оригинал неизменён. */
    for (i = 0; i < count; ++i) { /* Preserve source ordering / Сохранить исходный порядок. */
        printf("face %zu corners %zu %zu %zu\n", triangles[i].face, triangles[i].corner[0], /* Face and first corner / Грань и первый угол. */
            triangles[i].corner[1], triangles[i].corner[2]); /* Remaining corners / Остальные углы. */
    } /* No GPU resources allocated / GPU-ресурсы не выделены. */
    modelio_obj_triangles_free(triangles); /* Release only derived data / Освободить производные данные. */
    modelio_obj_free(mesh); /* Release original / Освободить оригинал. */
    return 0; /* Success / Успех. */
} /* End of example / Конец примера. */
