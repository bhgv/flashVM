# modelio_ply_encode

[English](modelio_ply_encode.md) · [PLY](PLY.ru.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_write.c)

```c
#include <modelio/ply.h>
modelio_ply_status modelio_ply_encode(const modelio_ply_mesh *mesh,
    modelio_ply_encoding encoding, size_t max_bytes, void **out, size_t *out_size);
```

Стабильная заимствованная сетка и массивы; MODELIO_PLY_ASCII, MODELIO_PLY_BINARY_LE или MODELIO_PLY_BINARY_BE. Требуются непрерывные диапазоны граней, допустимые индексы, атрибуты и конечные присутствующие координаты. MODELIO_PLY_UV записывает пару s/t; MODELIO_PLY_CORNER_UV требует непустые грани и массив corner_uv ровно из 2*index_count доступных float, число углов грани не более UINT32_MAX/2. Явные edges[edge_count] записываются после граней, каждый конец uint32 в диапазоне вершин, RGB/alpha независимо от цветов вершин. EDGE_ALPHA требует EDGE_RGB. max_bytes ограничивает точный выход без NUL. При ошибке оба результата неизменны. Освободить [modelio_ply_free_bytes](modelio_ply_free_bytes.ru.md). Binary требует нативного float IEEE binary32.

Независимые нормали/RGBA граней обозначаются MODELIO_PLY_FACE_NORMALS, MODELIO_PLY_FACE_RGB и MODELIO_PLY_FACE_ALPHA; лимит включает sizeof(modelio_ply_face) каждой грани. Пересобрать ABI вместе.
