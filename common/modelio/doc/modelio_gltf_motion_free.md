# modelio_gltf_motion_free

[Русский](modelio_gltf_motion_free.ru.md)

```c
#include "modelio/gltf_motion.h"
void modelio_gltf_motion_free(modelio_gltf_motion *motion);
```

Link modelio as C99. Supply motion from a successful [decode](modelio_gltf_decode_motion.md) or NULL. Releases the record and pose storage synchronously and returns void. Finish all reads before freeing the result once. The input file can be released immediately after decoding.

```c
modelio_gltf_motion *clip = NULL;
if (modelio_gltf_decode_motion(data, size, 0, budget, &clip) == MODELIO_GLB_OK) {
    printf("%lu / %lu\n", (unsigned long)clip->joint_count, (unsigned long)clip->key_count);
    modelio_gltf_motion_free(clip);
}
```
