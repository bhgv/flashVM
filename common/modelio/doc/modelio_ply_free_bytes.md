# modelio_ply_free_bytes

[Русский](modelio_ply_free_bytes.ru.md) · [PLY](PLY.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_write.c)

```c
#include <modelio/ply.h>
void modelio_ply_free_bytes(void *bytes);
```

Release the owned byte buffer from [modelio_ply_encode](modelio_ply_encode.md). NULL is accepted; do not release borrowed input or reuse the freed buffer.
