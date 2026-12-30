# modelio_gltf_free

[English](modelio_gltf_free.md) · [glTF](GLTF.ru.md) · [Заголовок](../include/modelio/gltf.h) · [Код](../src/gltf_mesh.c)

```c
#include <modelio/gltf.h>
void modelio_gltf_free(modelio_gltf_mesh *mesh);
```

Связывать с `modelio`. Освобождает массивы и сетку, полученные [modelio_gltf_decode_primitive](modelio_gltf_decode_primitive.ru.md), ровно один раз. NULL не делает ничего. Возврата и кода ошибки нет. Все указатели на сетку и массивы недействительны; вход GLB независим, не освобождается. Требуется исключительное владение сеткой на время освобождения; без I/O и отмены. Вызывается из C90/C++98.

[Пример](../examples/gltf_primitive/README.ru.md).

Это правило также действует для поля mesh результата [modelio_gltf_decode_surface](modelio_gltf_decode_surface.ru.md). Изображения действительны, пока жив исходный GLB, независимо от сетки.
