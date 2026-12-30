# fvm_styxrpc_pcm_output

[Русский](FVM_STYXRPC_PCM_OUTPUT.ru.md) · [API](STYX_RPC_PCM.md)

Expose the existing media output callbacks.

## Syntax

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_output(FVM_StyxPcm *stream, FVM_MediaOutput *out);
```

Library: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Contract

stream: live playback stream, borrowed through table lifetime; out: required result cleared on failure. FVM_OK installs write (same as send) and stop (idempotent close of fid, not proof of remote effect after disconnect); FVM_INVALID_ARGUMENT for invalid stream or output; FVM_NOT_FOUND if retired. Publication itself performs no I/O. Call callbacks only on a host I/O worker, serialized; unregister before closing stream. Stop is destructive, no implicit reopen.

[Example and platform constraints](STYX_RPC_PCM.md) · [Executable test](../../disVM/native/media/TUTORIAL.md)
