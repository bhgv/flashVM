# modelio_mtl_find

[English](modelio_mtl_find.md) · [MTL](MTL.ru.md) · [C header](../include/modelio/mtl.h) · [Source](../src/mtl_read.c)

```c
#include <modelio/mtl.h>
modelio_mtl_status modelio_mtl_find(const modelio_mtl_library *library,
    const void *name, size_t name_size, size_t *out_index);
```

Заимствовать прочитанную библиотеку и точные непустые байты имени, без
завершающего NUL. Подходит для сохранённого аргумента OBJ usemtl. Поиск по
порядку объявлений без памяти. OK записывает индекс с нуля единственного
совпадения; NOT_FOUND или AMBIGUOUS сохраняют индекс. ARGUMENT — отсутствующий
указатель, нулевая длина или неверный диапазон имени. Линейно по объявлениям
и сравниваемым байтам; без глобального реестра и разрешения путей.
