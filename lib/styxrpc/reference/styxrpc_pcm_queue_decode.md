# styxrpc_pcm_queue_decode

[Русский](styxrpc_pcm_queue_decode.ru.md) · [DQP1](../PCM_QUEUE.md)

```c
#include "styxrpc/pcm_queue.h"
int styxrpc_pcm_queue_decode(const void *bytes, size_t size, StyxRpcPcmQueueStatus *status);
```

Borrow the source and caller-owned destination. size must equal 40 bytes. Return 1 on success, 0 on invalid pointers/length/fields (including reserved bits and magic for decode), leaving destination unchanged. No I/O or allocation; thread safe with distinct destination buffers. Library: StyxRpc::rpc.

[Test](../../../disVM/native/media/tests/queue.c)

[Declaration](../include/styxrpc/pcm_queue.h#L40) · [Implementation](../protocol/pcm_queue.c)
