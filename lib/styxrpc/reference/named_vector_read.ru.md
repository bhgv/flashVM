# styxrpc_named_vector_read

[English](named_vector_read.md) · [Объявление](../include/styxrpc/named_channel.h#L53) · [Код](../src/named_cell_wire.c#L192)

```c
#include <styxrpc/named_channel.h>
int styxrpc_named_vector_read(const void *frame, size_t size,
    StyxRpcNamedField *fields, size_t capacity, size_t *count);
```

StyxRpc::rpc

Читает заимствованный полный кадр `frame` из `size` байтов. Передайте
записываемый массив `fields` из `capacity` позиций и выход `count`.
При успехе возвращает 1, выдаёт число полей и представления их кадров.
Они заимствуют байты `frame` до его освобождения или перезаписи. При
неверной форме, нехватке позиций или неверном указателе возвращает 0 и
сохраняет выходы. Функция не выделяет память, не выполняет I/O и не открывает
аренды. После чтения подключите нужные ячейки отдельными fid до следующей
операции на канале.

```c
StyxRpcNamedField items[STYXRPC_NAMED_VECTOR_SLOTS];
size_t count;
int ok = styxrpc_named_vector_read(frame, length, items,
    STYXRPC_NAMED_VECTOR_SLOTS, &count);
```

[Protocol](named_channel.ru.md) · [styxrpc_named_vector_write](named_vector_write.ru.md) · [C test](../tests/named_cell.c)
