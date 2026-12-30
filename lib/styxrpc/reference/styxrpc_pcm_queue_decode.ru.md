# styxrpc_pcm_queue_decode

[English](styxrpc_pcm_queue_decode.md) · [DQP1](../PCM_QUEUE.ru.md)

```c
#include "styxrpc/pcm_queue.h"
int styxrpc_pcm_queue_decode(const void *bytes, size_t size, StyxRpcPcmQueueStatus *status);
```

Заимствовать вход и буфер выхода вызывающего. size ровно 40 байт. 1 при успехе, 0 при неверных указателях/длине/полях (включая резерв и сигнатуру при decode), не меняя выход. Без I/O и выделения памяти; потоки с разными буферами выхода независимы. Библиотека: StyxRpc::rpc.

[Тест](../../../disVM/native/media/tests/queue.c)

[Объявление](../include/styxrpc/pcm_queue.h#L40) · [Реализация](../protocol/pcm_queue.c)
