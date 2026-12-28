# modelio_ply_decode

[English](modelio_ply_decode.md) · [PLY](PLY.ru.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_read.c)

```c
#include <modelio/ply.h>
modelio_ply_status modelio_ply_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_ply_mesh **out);
```

Ненулевой стабильный вход доступной длины size. Лимит включает структуру сетки и собственные массивы без входа, постоянной рабочей памяти и накладных расходов аллокатора. UV вершины хранится в вершине; при MODELIO_PLY_CORNER_UV лимит дополнительно включает 2*index_count float в отдельном corner_uv. Лимит включает edge_count*sizeof(modelio_ply_edge) для явных рёбер. edge может идти до/после face; оба индекса в диапазоне, цвет ребра независим. См. [профиль UV и ABI](PLY.ru.md#текстурные-координаты-и-abi-02745). При успехе новая собственная сетка; освободить [modelio_ply_free](modelio_ply_free.ru.md). При ошибке *out не меняется. ARGUMENT — нет указателя; MALFORMED — неверные данные; LIMIT — лимит/переполнение; MEMORY — отказ выделения; UNSUPPORTED — неподдержанная схема.

Независимые нормали/RGBA граней обозначаются MODELIO_PLY_FACE_NORMALS, MODELIO_PLY_FACE_RGB и MODELIO_PLY_FACE_ALPHA; лимит включает sizeof(modelio_ply_face) каждой грани. Пересобрать ABI вместе.
