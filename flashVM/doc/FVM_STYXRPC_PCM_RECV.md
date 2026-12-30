# fvm_styxrpc_pcm_recv

[Русский](FVM_STYXRPC_PCM_RECV.ru.md) · [API](STYX_RPC_PCM.md)

Capture a bounded native PCM frame.

## Syntax

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_recv(FVM_StyxPcm *stream, size_t frames, short *destination,
    size_t capacity_values, FVM_MediaFrame *out_frame);
```

Library: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Contract

stream: live capture stream; frames: 1–4096 sample frames; destination: caller-owned aligned native short array; capacity_values: array length in total channel values (at least frames*channels); out_frame: required output, cleared on every failure, borrows destination on success. FVM_OK yields an audio frame with exact geometry and no timestamp; FVM_INVALID_ARGUMENT for bad input, FVM_NOT_FOUND after stop, FVM_ERROR on failed/short/canceled transfer, retiring the fid. Do not consume destination on failure. May wait, serialize on I/O worker.

[Example and platform constraints](STYX_RPC_PCM.md) · [Executable test](../../disVM/native/media/TUTORIAL.md)
