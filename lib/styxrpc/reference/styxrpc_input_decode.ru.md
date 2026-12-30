# styxrpc_input_decode

[English](styxrpc_input_decode.md) · [DVI1](../INPUT_STREAM.ru.md)

## Синтаксис

```c
#include "styxrpc/input_stream.h"
int styxrpc_input_decode(const void *bytes, size_t size, StyxRpcInputEvent *event);
```

## Контракт

bytes — заимствованные байты, size строго 64; event — доступная для записи структура. Проверяет сигнатуру и декодирует во временную структуру. Возвращает 1 при успехе, 0 при NULL, неверном размере, виде, фазе, флагах, неиспользуемых полях или UTF-8. Выход при ошибке не меняется. Нет I/O, выделения, блокировок или изменения прав. Потокобезопасен с отдельными буферами. Доступен в C SDK StyxRpc::rpc.

## Пример

```c
StyxRpcInputEvent event = {0};
unsigned char bytes[STYXRPC_INPUT_BYTES];
event.kind = STYXRPC_INPUT_RESET;
if (!styxrpc_input_encode(&event, bytes, sizeof(bytes))) return 1;
if (!styxrpc_input_decode(bytes, sizeof(bytes), &event)) return 1;
```

[Тест](../../../disVM/native/media/tests/input_wire.c) · [Header](../include/styxrpc/input_stream.h) · [Implementation](../protocol/input_stream.c)
