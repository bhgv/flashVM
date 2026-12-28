/* Copyright (c) 2026 bhgv
 * EN/RU: Export and recover an original indexed mesh / Записать и прочитать
 * оригинальную индексированную сетку.
 */
#include "modelio/gltf.h" /* Mesh and GLB API / API сетки и GLB. */
#include <stdio.h> /* Report / Вывод. */


/* EN/RU: Encode one mesh, validate owned geometry and release /
 * Записать сетку, проверить владеющую геометрию, освободить.
 */
int main(void)
{ /* Begin program / Начало. */
    modelio_gltf_vertex v[3] = { /* Original XYZ, unit normal, UV / Исходные данные. */
        {{0,0,0}, {0,0,1}, {0,0}}, /* Origin / Начало. */
        {{1,0,0}, {0,0,1}, {1,0}}, /* Second / Вторая. */
        {{0,1,0}, {0,0,1}, {0,1}} /* Third / Третья. */
    }; /* Stable caller arrays / Стабильные массивы вызывающего. */
    size_t indices[3] = {0,1,2}; /* Winding / Порядок обхода. */
    modelio_gltf_mesh source = {v,indices,3,3,1,1,0,0}; /* With normal/UV, no material / С normal/UV, без материала. */
    void *bytes; /* Owned GLB / Владеющий GLB. */
    size_t size; /* Exact output bytes / Точные байты. */
    modelio_gltf_mesh *decoded; /* Owned decoded mesh / Владеющая сетка. */
    modelio_glb_status status; /* API status / Статус API. */
    if (modelio_gltf_encode_mesh(&source, 4096, &bytes, &size) != MODELIO_GLB_OK) { /* Exact wire cap / Лимит. */
        return 1; /* No result on error / Нет результата. */
    } /* End writer check / Конец проверки. */
    status = modelio_gltf_decode_primitive(bytes, size, 0, 0, 65536, &decoded); /* Decode first primitive / Первый примитив. */
    modelio_glb_free_bytes(bytes); /* Release GLB, source/decoded independent / Освободить GLB. */
    if (status != MODELIO_GLB_OK) { /* Decode failed / Ошибка декодирования. */
        return 1; /* No mesh to release / Нет сетки. */
    } /* End decoder check / Конец проверки. */
    printf("GLB %lu bytes, %lu vertices, %lu indices\n", (unsigned long)size, /* Report / Вывод. */
        (unsigned long)decoded->vertex_count, (unsigned long)decoded->index_count); /* Counts / Числа. */
    modelio_gltf_free(decoded); /* Only decoded is dynamically owned / Только decoded выделен. */
    return 0; /* Success / Успех. */
} /* End program / Конец. */
