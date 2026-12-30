# dvm_pcm_open

[Русский](dvm_pcm_open.ru.md) · [API](../REFERENCE.md)

Create a one-direction byte stream.

## Syntax

```c
#include "pcm.h"

DvmPcmStream *dvm_pcm_open(const DvmPcmDriver *driver, void *state,
    unsigned direction, DvmPcmFormat format);
```

Library: `disvm_pcm`.

## Contract

driver: nonnull callback table, borrowed; state: optional borrowed device configuration; direction: DVM_PCM_CAPTURE or DVM_PCM_PLAYBACK (not both); format: exact S16LE interleaved rate/channels. Returns an owned stream or NULL on invalid arguments, allocation failure, absent/refused device or driver format refusal. Opens device synchronously on caller; no cancel parameter. Driver state/table must outlive stream, calls on same stream must be serialized.

## Example fragment

```c
DvmPcmStream *s = dvm_pcm_open(driver, state, DVM_PCM_CAPTURE,
    (DvmPcmFormat){48000, 2});
if (!s) return 1;
dvm_pcm_close(s);
```

[Build and availability](../README.md) · [Working example](../TUTORIAL.md)
