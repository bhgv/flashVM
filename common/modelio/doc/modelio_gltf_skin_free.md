# modelio_gltf_skin_free

[Русский](modelio_gltf_skin_free.ru.md) · [ModelIO](../README.md) · [modelio_gltf_decode_skin](modelio_gltf_decode_skin.md)

```c
#include "modelio/gltf_skin.h"
void modelio_gltf_skin_free(modelio_gltf_skin *skin);
```

Pass the owned skin from a successful decode or NULL. This synchronous call releases mesh arrays, weights and the structure itself. It returns void and leaves the input GLB alone. Finish all reads first. Joint and vertex pointers expire on return. Do not free the same allocation twice.

```c
modelio_gltf_skin *rig = NULL;
if (modelio_gltf_decode_skin(bytes, length, budget, &rig) == MODELIO_GLB_OK) {
    printf("%lu\n", (unsigned long)rig->joint_count);
    modelio_gltf_skin_free(rig);
}
```

See the [executable fixture and boundary checks](../tests/gltf_skin_test.c). [C API](../include/modelio/gltf_skin.h) · [C99](../src/gltf_skin.inc)
