# modelio_gltf_motion_free

[English](modelio_gltf_motion_free.md)

```c
#include "modelio/gltf_motion.h"
void modelio_gltf_motion_free(modelio_gltf_motion *motion);
```

Библиотека modelio на C99. Передайте motion из успешного [декодирования](modelio_gltf_decode_motion.ru.md) либо NULL. Синхронно освобождает результат и массив поз, возвращает void. Завершите чтение всех указателей до вызова. Повторно освобождать результат нельзя. Входной файл можно освободить сразу после декодирования.

```c
modelio_gltf_motion *clip = NULL;
if (modelio_gltf_decode_motion(data, size, 0, budget, &clip) == MODELIO_GLB_OK) {
    printf("%lu / %lu\n", (unsigned long)clip->joint_count, (unsigned long)clip->key_count);
    modelio_gltf_motion_free(clip);
}
```
