# modelio_gltf_scene_free

[Русский](modelio_gltf_scene_free.ru.md) · [Decode](modelio_gltf_decode_scene.md) · [Header](../include/modelio/gltf.h) · [Source](../src/gltf_scene.c)

```c
#include <modelio/gltf.h>
void modelio_gltf_scene_free(modelio_gltf_scene *scene);
```

Release an owned successful result from `modelio_gltf_decode_scene`, including all node/matrix storage. NULL is accepted. No return value, I/O or callbacks. The original GLB is not owned and is not accessed. Caller must exclude all concurrent uses; after release no pointer into the result is valid. Do not call twice with the same non-NULL pointer.

[Example](../examples/gltf_scene/README.md).
