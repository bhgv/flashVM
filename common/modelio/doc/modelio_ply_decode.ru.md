# modelio_ply_decode

[English](modelio_ply_decode.md) · [PLY](PLY.ru.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_read.c)

```c
#include <modelio/ply.h>
modelio_ply_status modelio_ply_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_ply_mesh **out);
```

Ненулевой стабильный вход доступной длины size. Лимит включает структуру сетки и собственные массивы без входа, постоянной рабочей памяти и накладных расходов аллокатора. При успехе новая собственная сетка; освободить [modelio_ply_free](modelio_ply_free.ru.md). При ошибке *out не меняется. ARGUMENT — нет указателя; MALFORMED — неверные данные; LIMIT — лимит/переполнение; MEMORY — отказ выделения; UNSUPPORTED — неподдержанная схема.
