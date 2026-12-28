/* Copyright (c) 2026 bhgv
 * EN/RU: Extract a mesh-local triangle / Извлечь локальный треугольник.
 */
#include "modelio/gltf.h" /* Host geometry API / API геометрии. */
#include <stdio.h> /* Report decoded result / Вывод результата. */


/* EN/RU: Create original GLB, extract triangle and release both allocations /
 * Создать исходный GLB, извлечь треугольник и освободить оба выделения.
 */
int main(void)
{ /* Begin program / Начало. */
    static const char json[] = /* Original minimal mesh metadata / Метаданные. */
        "{\"asset\":{\"version\":\"2.0\"}," /* Asset version / Версия модели. */
        "\"buffers\":[{\"byteLength\":36}]," /* Embedded bytes / Встроенные байты. */
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36}]," /* One range / Диапазон. */
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"}]," /* XYZ binary32. */
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}]}"; /* No index accessor / Без индексов. */
    static const unsigned char positions[36] = { /* Original little-endian XYZ / Исходные XYZ LE. */
        0,0,0,0, 0,0,0,0, 0,0,0,0, /* Origin / Начало координат. */
        0,0,128,63, 0,0,0,0, 0,0,0,0, /* (1,0,0). */
        0,0,0,0, 0,0,128,63, 0,0,0,0 /* (0,1,0). */
    }; /* End authored triangle / Конец треугольника. */
    void *glb; /* Owned container / Владеющий контейнер. */
    size_t size; /* Exact input length / Точная длина. */
    modelio_gltf_mesh *mesh; /* Owned decoded mesh / Владеющая сетка. */
    modelio_glb_status status; /* Decode status / Статус. */
    if (modelio_glb_encode(json, sizeof(json) - 1, positions, sizeof(positions), /* No NUL / Без NUL. */
                           4096, &glb, &size) != MODELIO_GLB_OK) { /* Wire allocation cap / Лимит. */
        return 1; /* No result on error / Нет результата. */
    } /* End encode check / Конец проверки. */
    status = modelio_gltf_decode_primitive(glb, size, 0, 0, 65536, &mesh); /* First primitive / Первый примитив. */
    modelio_glb_free_bytes(glb); /* Mesh has its own arrays / Сетка имеет свои массивы. */
    if (status != MODELIO_GLB_OK) { /* Explicit failure / Явный отказ. */
        return 1; /* Nothing to release / Нечего освобождать. */
    } /* End decode check / Конец проверки. */
    printf("%lu vertices, %lu triangles; indices %lu,%lu,%lu\n", /* Decoded result / Результат. */
        (unsigned long)mesh->vertex_count, (unsigned long)(mesh->index_count / 3), /* Counts / Числа. */
        (unsigned long)mesh->indices[0], (unsigned long)mesh->indices[1], (unsigned long)mesh->indices[2]); /* Generated / Генерируемые. */
    modelio_gltf_free(mesh); /* Consume owned result / Освобождение сетки. */
    return 0; /* Success / Успех. */
} /* End program / Конец. */
