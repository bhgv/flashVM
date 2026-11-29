# styxrpc_named_vector_write

[English](named_vector_write.md) · [Объявление](../include/styxrpc/named_channel.h#L61) · [Код](../src/named_cell_wire.c#L134)

```c
#include <styxrpc/named_channel.h>
int styxrpc_named_vector_write(const StyxRpcNamedField *fields, size_t count,
    void *frame, size_t capacity, size_t *size);
```

StyxRpc::rpc

Читает `count` заимствованных полей `fields` и копирует полные кадры в
отдельный записываемый буфер `frame` из `capacity` байтов. При успехе
возвращает 1 и записывает длину в `size`. Неверный кадр, нехватка места,
неверный указатель или превышение пределов возвращает 0. Буфер и `size`
сохраняются. Функция не выделяет память и не удерживает ячейки. Отправитель
держит аренды до передачи кадра реестру через именованный канал.

```c
unsigned char frame[128];
size_t length;
int ok = styxrpc_named_vector_write(items, count, frame, sizeof(frame), &length);
```

[Protocol](named_channel.ru.md) · [styxrpc_named_vector_read](named_vector_read.ru.md) · [C test](../tests/named_cell.c)
