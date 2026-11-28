# styxrpc_ref_names_same

[English](ref_names_same.md) · [Объявление](../include/styxrpc/ref_names.h#L82) · [Метаданные ADT](../REF_NAMES.ru.md)

Сравнивает имена полей двух вхождений одного типа.

## Синтаксис

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_same(StyxRpcRefNames sites, unsigned first,
    unsigned second, size_t width);
```

`StyxRpc::rpc`

## Параметры и результат

`sites` — проверенная карта метода. `first` и `second` задают позиции. `width` — длина уже сопоставленного токена типа вместе с вложенными типами. Результат 1 подтверждает совпадение имён на равных относительных позициях, 0 означает различие. Используйте проверку перед передачей одного именованного объекта в две позиции ref.

Операция работает с локальными байтами без выделений памяти и сетевого ожидания. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
