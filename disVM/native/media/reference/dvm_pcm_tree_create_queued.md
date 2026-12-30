# dvm_pcm_tree_create_queued

[Русский](dvm_pcm_tree_create_queued.ru.md) · [API](../REFERENCE.md)

```c
#include "pcm_tree.h"
DvmPcmTree *dvm_pcm_tree_create_queued(const DvmPcmDriver *driver, void *state,
    unsigned directions, DvmPcmFormat format, const DvmPcmQueueDriver *queue);
```

Borrow the base driver and state configuration and exact format (8000–192000 Hz, one/two S16LE channels), directions (capture/playback mask). Optional queue table must supply all six callbacks and playback grant; NULL preserves the legacy tree. Return owned immutable tree or NULL on invalid input/allocation failure. No device opens until a fid is opened. Tables/state outlive all fids and tree. Destroy only after server teardown. Library: disvm_pcm_tree (hosted SDK).

[Protocol](../PLAYBACK_QUEUE.md) · [Test](../tests/queue.c)

[Declaration / Объявление](../pcm_tree.h#L31) · [Driver / Драйвер](../pcm_queue_driver.h) · [Implementation / Реализация](../pcm_tree.c)
