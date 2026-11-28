# styxrpc_ref_names_method

[English](ref_names_method.md) · [Объявление](../include/styxrpc/ref_names.h#L67) · [Метаданные ADT](../REF_NAMES.ru.md)

Выбирает проверенную карту полей точного экспорта.

## Синтаксис

```c
#include <styxrpc/ref_names.h>
StyxRpcRefNames styxrpc_ref_names_method(StyxRpcRefNames file,
    const char *name, uint32_t signature);
```

`StyxRpc::rpc`

## Параметры и результат

`file` — проверенные метаданные. `name` задаёт точное имя экспорта с завершающим NUL, а `signature` — его сигнатуру. Возвращаемый диапазон заимствует байты файла. При отсутствии имени или сигнатуры результат пуст.

Операция работает с локальными байтами без выделений памяти и сетевого ожидания. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
