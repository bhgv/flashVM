# styxrpc_ref_names_profile

[English](ref_names_profile.md) · [Объявление](../include/styxrpc/ref_names.h#L60) · [Метаданные ADT](../REF_NAMES.ru.md)

Сверяет необязательный файл с компилированным интерфейсом.

## Синтаксис

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_profile(StyxRpcRefNames file,
    const void *profile, size_t size);
```

`StyxRpc::rpc`

## Параметры и результат

`file` содержит метаданные целиком. `profile` длиной `size` байт содержит `.interface` удерживаемого каталога. Результат 1 подтверждает корректные уникальные экспорты. Результат 0 означает повреждение, повтор экспорта либо несовпадение сигнатуры или схемы. Оба входа остаются у вызывающего.

Операция работает с локальными байтами без выделений памяти и сетевого ожидания. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
