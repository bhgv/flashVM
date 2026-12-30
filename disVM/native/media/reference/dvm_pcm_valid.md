# dvm_pcm_valid

[Русский](dvm_pcm_valid.ru.md) · [API](../REFERENCE.md)

Validate exact PCM geometry before opening.

## Syntax

```c
#include "pcm.h"

int dvm_pcm_valid(DvmPcmFormat format);
```

Library: `disvm_pcm`.

## Contract

format: rate in Hz (8000–192000), channels 1 or 2. Returns 1 for valid, 0 otherwise. No I/O, allocation, ownership transfer or blocking. Thread-safe with a value argument.

## Example fragment

```c
if (!dvm_pcm_valid((DvmPcmFormat){48000, 2})) return 1;
```

[Build and availability](../README.md) · [Working example](../TUTORIAL.md)
