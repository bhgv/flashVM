# modelio_gltf_skin_free

[English](modelio_gltf_skin_free.md) · [ModelIO](../README.ru.md) · [modelio_gltf_decode_skin](modelio_gltf_decode_skin.ru.md)

```c
#include "modelio/gltf_skin.h"
void modelio_gltf_skin_free(modelio_gltf_skin *skin);
```

Передайте skin, полученный при успешном чтении GLB, либо NULL. Функция синхронно освобождает массивы сетки, веса и саму структуру. Она ничего не возвращает и не освобождает исходный GLB. До вызова дождитесь всех читателей. После вызова указатели на кости и вершины недействительны. Повторное освобождение запрещено.

```c
modelio_gltf_skin *rig = NULL;
if (modelio_gltf_decode_skin(bytes, length, budget, &rig) == MODELIO_GLB_OK) {
    printf("%lu\n", (unsigned long)rig->joint_count);
    modelio_gltf_skin_free(rig);
}
```

С примером сборки и проверкой границ знакомит [тест](../tests/gltf_skin_test.c). [C API](../include/modelio/gltf_skin.h) · [C99](../src/gltf_skin.inc)
