# modelio_mtl_decode

[English](modelio_mtl_decode.md) · [MTL](MTL.ru.md) · [C header](../include/modelio/mtl.h) · [Source](../src/mtl_read.c)

```c
#include <modelio/mtl.h>
modelio_mtl_status modelio_mtl_decode(const void *data, size_t size,
    size_t max_library_bytes, modelio_mtl_library **out);
```

Стабильный ненулевой заимствованный диапазон data доступной длины size,
включая ненулевой указатель при нулевой длине. max_library_bytes включает
открытую структуру, массив материалов и сохраняемые байты строк; не включает
вход, постоянную рабочую память стека и метаданные аллокатора. Два линейных
прохода: подсчёт и проверка, затем точные массивы. Успешный пустой файл
возвращает выделенную пустую библиотеку. Публикация *out только при успехе.
ARGUMENT — обязательный NULL, MALFORMED — неверная запись/значение,
LIMIT — отказ бюджета, MEMORY — отказ выделения, UNSUPPORTED — неподдержанная
грамматика. Освободить [modelio_mtl_free](modelio_mtl_free.ru.md).

Типизированные опции входят в лимит памяти записи материала; см. [грамматику и ABI](MTL.ru.md#типизированные-опции-карт-02742). Пересобрать вызывающий код с увеличенной записью.
