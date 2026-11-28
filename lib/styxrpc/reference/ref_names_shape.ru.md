# styxrpc_ref_names_shape

[English](ref_names_shape.md) · [Объявление](../include/styxrpc/ref_names.h#L53) · [Метаданные ADT](../REF_NAMES.ru.md)

Сверяет полную карту имён метода с его схемами.

## Синтаксис

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_shape(StyxRpcRefNames sites,
    const char *arguments, const char *result);
```

`StyxRpc::rpc`

## Параметры и результат

`sites` — карта полей метода. `arguments` и `result` задают проверенные полные схемы вызова с завершающим NUL. Функция возвращает 1, если обязательные позиции ref и необязательные позиции ADT по значению идут в порядке схемы и имеют допустимые имена и число полей. Возвращает 0 при пропущенной позиции ref, лишней позиции или повреждённой карте. Входы остаются заимствованными.

Операция работает с локальными байтами без выделений памяти и сетевого ожидания. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
