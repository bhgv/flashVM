# styxrpc_pcm_queue_encode

[English](styxrpc_pcm_queue_encode.md) · [DQP1](../PCM_QUEUE.ru.md)

```c
#include "styxrpc/pcm_queue.h"
int styxrpc_pcm_queue_encode(const StyxRpcPcmQueueStatus *status, void *bytes, size_t size);
```

Заимствовать вход и буфер выхода вызывающего. size ровно 40 байт. 1 при успехе, 0 при неверных указателях/длине/полях (включая резерв и сигнатуру при decode), не меняя выход. Без I/O и выделения памяти; потоки с разными буферами выхода независимы. Библиотека: StyxRpc::rpc.

[Тест](../../../disVM/native/media/tests/queue.c)

[Объявление](../include/styxrpc/pcm_queue.h#L39) · [Реализация](../protocol/pcm_queue.c)
