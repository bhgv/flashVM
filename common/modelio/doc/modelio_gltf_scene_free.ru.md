# modelio_gltf_scene_free

[English](modelio_gltf_scene_free.md) · [Декодирование](modelio_gltf_decode_scene.ru.md) · [Заголовок](../include/modelio/gltf.h) · [Исходник](../src/gltf_scene.c)

```c
#include <modelio/gltf.h>
void modelio_gltf_scene_free(modelio_gltf_scene *scene);
```

Освободить владеющий успешный результат `modelio_gltf_decode_scene`, включая все узлы и матрицы. NULL допустим. Без результата, I/O или callback. Исходный GLB не принадлежит сцене и не используется. Вызывающий исключает параллельный доступ; после освобождения все указатели внутрь результата недействительны. Не вызывать повторно с тем же ненулевым указателем.

[Пример](../examples/gltf_scene/README.ru.md).
