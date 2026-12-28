# modelio_ply_free_bytes

[English](modelio_ply_free_bytes.md) · [PLY](PLY.ru.md) · [C header](../include/modelio/ply.h) · [Source](../src/ply_write.c)

```c
#include <modelio/ply.h>
void modelio_ply_free_bytes(void *bytes);
```

Освобождает собственный буфер [modelio_ply_encode](modelio_ply_encode.ru.md). NULL допустим; не освобождать заимствованный вход и не использовать освобождённый буфер.
