# styxrpc_input_encode

[English](styxrpc_input_encode.md) · [DVI1](../INPUT_STREAM.ru.md)

## Синтаксис

```c
#include "styxrpc/input_stream.h"
int styxrpc_input_encode(const StyxRpcInputEvent *event, void *bytes, size_t size);
```

## Контракт

event — заимствованная инициализированная структура; bytes — доступный для записи буфер, size строго 64. Кодирует по полям, не копирует образ структуры. Возвращает 1 при успехе, 0 при NULL, неверном размере, виде, фазе, флагах, неиспользуемых полях или UTF-8. Выход при ошибке не меняется. Нет I/O, выделения, блокировок или изменения прав. Потокобезопасен с отдельными буферами. Доступен в C SDK StyxRpc::rpc.

## Пример

```c
StyxRpcInputEvent event = {0};
unsigned char bytes[STYXRPC_INPUT_BYTES];
event.kind = STYXRPC_INPUT_RESET;
if (!styxrpc_input_encode(&event, bytes, sizeof(bytes))) return 1;
```

[Тест](../../../disVM/native/media/tests/input_wire.c) · [Header](../include/styxrpc/input_stream.h) · [Implementation](../protocol/input_stream.c)
