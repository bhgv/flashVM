# modelio_mtl_free

[Русский](modelio_mtl_free.ru.md) · [MTL](MTL.md) · [C header](../include/modelio/mtl.h) · [Source](../src/mtl_read.c)

```c
#include <modelio/mtl.h>
void modelio_mtl_free(modelio_mtl_library *library);
```

Release the owned library returned by [modelio_mtl_decode](modelio_mtl_decode.md),
including material and text arrays. NULL is safe. Every borrowed field,
material pointer and name/path span becomes invalid. Does not release input,
OBJ meshes, textures or any host resource. Do not free the same result twice.
