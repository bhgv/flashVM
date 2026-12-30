# fvm_styxrpc_pcm_close

[Русский](FVM_STYXRPC_PCM_CLOSE.ru.md) · [API](STYX_RPC_PCM.md)

Consume the owned exact stream.

## Syntax

```c
#include "flashvm/styxrpc_pcm.h"

void fvm_styxrpc_pcm_close(FVM_StyxPcm *stream);
```

Library: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Contract

stream: owned handle or NULL. No result; sends clunk for a still-live fid, frees scratch/handle. May wait, serialize with transfers on I/O worker. Retire borrowed output callbacks before close; stop/state remain borrowed, not freed. Clunk is not proof of physical device stop after connection loss.

[Example and platform constraints](STYX_RPC_PCM.md) · [Executable test](../../disVM/native/media/TUTORIAL.md)
