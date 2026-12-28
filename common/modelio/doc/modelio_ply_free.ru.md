# modelio_ply_free

[English](modelio_ply_free.md) · [PLY](PLY.ru.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_read.c)

```c
#include <modelio/ply.h>
void modelio_ply_free(modelio_ply_mesh *mesh);
```

Освобождает полный собственный результат [modelio_ply_decode](modelio_ply_decode.ru.md), включая вершины, грани, индексы, UV углов и явные рёбра. NULL допустим. Не применять к заимствованной или стековой сетке; указатели после освобождения недействительны.
