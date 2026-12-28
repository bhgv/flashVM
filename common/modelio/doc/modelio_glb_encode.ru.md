# modelio_glb_encode

[English](modelio_glb_encode.md) · [GLB](GLB.ru.md) · [Заголовок](../include/modelio/glb.h) · [Исходник](../src/glb.c)

```c
#include <modelio/glb.h>
modelio_glb_status modelio_glb_encode(const void *json, size_t json_size,
    const void *bin, size_t bin_size, size_t max_bytes, void **out,
    size_t *out_size);
```

- json/json_size: ненулевой указатель на стабильные байты объекта JSON UTF-8 (без NUL); проверка полного синтаксиса без семантики и схемы.
- bin/bin_size: стабильные доступные байты. NULL с нулевым размером пропускает BIN; NULL с ненулевым — ARGUMENT; ненулевой указатель с нулевым — явно пустой BIN (обычно пропускается).
- max_bytes: лимит точного выделения с заголовками и дополнениями. До проверки размеров содержимое не читается. JSON дополняется пробелами, BIN нулями; без NUL в конце и неизвестных чанков.
- out/out_size: ненулевые отдельные переменные. При OK результат принадлежит вызывающему, освободить modelio_glb_free_bytes. При ошибке оба неизменны.
- ARGUMENT: указатели; MALFORMED: JSON/Unicode; LIMIT: глубина, длина формата или max_bytes; MEMORY: отказ выделения. Синхронно, потокобезопасно для независимых стабильных данных/результатов; без I/O и глобального состояния.

[Пример](../examples/glb_roundtrip/README.ru.md) · [Тест](../tests/glb_test.c).
