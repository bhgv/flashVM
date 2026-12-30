# dvm_pcm_send

[Русский](dvm_pcm_send.ru.md) · [API](../REFERENCE.md)

Submit bytes for playback, buffering a partial frame.

## Syntax

```c
#include "pcm.h"

int dvm_pcm_send(DvmPcmStream *stream, uint64_t offset, const void *bytes, size_t count,
    size_t *used, DvmPcmCancel cancel, void *state);
```

Library: `disvm_pcm`.

## Contract

stream: playback stream; offset: next acknowledged byte position; bytes: borrowed count bytes (NULL only for zero); used: nonnull result; cancel/state: optional stop predicate and state. Returns 1 with used=count, or 0 with used=0. Accepted bytes may still be queued. On backend failure or cancellation after effects, retire the stream because the effect may be partial; close/reopen, never replay. May wait for room; serialize on stream and avoid blocking VM/UI owner.

## Example fragment

```c
size_t used;
if (!dvm_pcm_send(s, 0, data, sizeof(data), &used, NULL, NULL)) return 1;
```

[Build and availability](../README.md) · [Working example](../TUTORIAL.md)
