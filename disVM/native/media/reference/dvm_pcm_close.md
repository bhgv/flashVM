# dvm_pcm_close

[Русский](dvm_pcm_close.ru.md) · [API](../REFERENCE.md)

Retire a stream and consume its device.

## Syntax

```c
#include "pcm.h"

void dvm_pcm_close(DvmPcmStream *stream);
```

Library: `disvm_pcm`.

## Contract

stream: owned stream or NULL. No return. Discards an incomplete frame and pending device audio, no drain guarantee. Call once after outstanding transfers finish; driver may wait for native callback teardown. Borrowed driver configuration is not freed.

## Example fragment

```c
dvm_pcm_close(s);
```

[Build and availability](../README.md) · [Working example](../TUTORIAL.md)
