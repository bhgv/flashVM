# styxrpc_ref_names_site

[English](ref_names_site.md) · [Объявление](../include/styxrpc/ref_names.h#L74) · [Метаданные ADT](../REF_NAMES.ru.md)

Читает имена полей в позиции схемы вызова.

## Синтаксис

```c
#include <styxrpc/ref_names.h>
unsigned styxrpc_ref_names_site(StyxRpcRefNames sites, unsigned position,
    const char *fields[STYXRPC_REF_NAMES_FIELDS]);
```

`StyxRpc::rpc`

## Параметры и результат

`sites` заимствует проверенную карту метода. `position` — смещение в байтах в схеме аргументов. Для результата к смещению прибавьте `STYXRPC_REF_NAMES_RESULT`. В `fields` нужно место для восьми указателей. Функция возвращает число выданных заимствованных имён. Ноль означает отсутствие позиции и сохраняет выход.

Операция работает с локальными байтами без выделений памяти и сетевого ожидания. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
