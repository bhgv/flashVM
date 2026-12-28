# modelio_ply_free

[Русский](modelio_ply_free.ru.md) · [PLY](PLY.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_read.c)

```c
#include <modelio/ply.h>
void modelio_ply_free(modelio_ply_mesh *mesh);
```

Release a complete result from [modelio_ply_decode](modelio_ply_decode.md), including its vertex, face, index, corner UV and explicit edge arrays. NULL is accepted. Do not call on borrowed or stack meshes; do not reuse freed pointers.
