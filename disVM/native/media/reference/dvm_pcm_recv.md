# dvm_pcm_recv

[Русский](dvm_pcm_recv.ru.md) · [API](../REFERENCE.md)

Capture exactly the requested number of bytes, preserving incomplete frames.

## Syntax

```c
#include "pcm.h"

int dvm_pcm_recv(DvmPcmStream *stream, uint64_t offset, void *bytes, size_t capacity,
    size_t *used, DvmPcmCancel cancel, void *state);
```

Library: `disvm_pcm`.

## Contract

stream: opened capture stream; offset: next acknowledged byte position starting at 0; bytes: destination of capacity bytes (NULL only if capacity=0); used: nonnull result count; cancel/state: optional borrowed stop predicate and argument. Returns 1 with used=capacity, otherwise 0 with used=0; invalid offset, direction, overflow and canceled/failed transactions are refused. On backend failure or cancellation after effects, retire stream; do not use partial output. May wait; invoke off UI/VM owner and serialize with close.

## Example fragment

```c
unsigned char data[257];
size_t used;
if (!dvm_pcm_recv(s, 0, data, sizeof(data), &used, NULL, NULL)) return 1;
```

[Build and availability](../README.md) · [Working example](../TUTORIAL.md)
