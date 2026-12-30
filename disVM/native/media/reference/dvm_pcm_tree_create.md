# dvm_pcm_tree_create

[Русский](dvm_pcm_tree_create.ru.md) · [API](../REFERENCE.md)

Create immutable device publication for a delegated mount.

## Syntax

```c
#include "pcm_tree.h"

DvmPcmTree *dvm_pcm_tree_create(const DvmPcmDriver *driver, void *state,
    unsigned directions, DvmPcmFormat format);
```

Library: `disvm_pcm_tree`.

## Contract

driver/state: borrowed table and configuration; directions: nonzero DVM_PCM_CAPTURE/PLAYBACK mask; format: exact S16LE geometry. Returns owned publication or NULL if invalid or allocation fails. Does not open hardware. Keep driver/state alive until tree destruction. No device I/O; no guest path assumed.

## Example fragment

```c
DvmPcmTree *tree = dvm_pcm_tree_create(driver, state, DVM_PCM_PLAYBACK,
    (DvmPcmFormat){48000, 2});
```

[Build and availability](../README.md) · [Working example](../TUTORIAL.md)
