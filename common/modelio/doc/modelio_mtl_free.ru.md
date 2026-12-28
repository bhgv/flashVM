# modelio_mtl_free

[English](modelio_mtl_free.md) · [MTL](MTL.ru.md) · [C header](../include/modelio/mtl.h) · [Source](../src/mtl_read.c)

```c
#include <modelio/mtl.h>
void modelio_mtl_free(modelio_mtl_library *library);
```

Освободить библиотеку, возвращённую [modelio_mtl_decode](modelio_mtl_decode.ru.md),
включая массивы материалов и текста. NULL безопасен. Заимствованные поля,
указатели на материалы, диапазоны имён и путей становятся недействительны.
Вход, OBJ, текстуры и прочие ресурсы хоста не освобождаются. Не освобождать
один результат дважды.
