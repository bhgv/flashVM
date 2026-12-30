# fvm_styxrpc_pcm_async_output

[Русский](FVM_STYXRPC_PCM_ASYNC_OUTPUT.ru.md) · [API](STYX_RPC_PCM_ASYNC.md)

## Syntax

```c
#include "flashvm/styxrpc_pcm_async.h"

FVM_Result fvm_styxrpc_pcm_async_output(FVM_StyxPcmAsync *queue,
    FVM_MediaOutput *out);
```

Library: `flashvm` (OS ports enabled, `FVM_ENABLE_STYXRPC=ON` and compatible SDK).

## Contract

Return the existing host media-output table, borrowing the live queue.

- `queue`: non-null owned async queue, may still be opening.
- `out`: required table, cleared before validation.

FVM_OK assigns struct_size, userdata, write and stop (the audio-only frame contract). FVM_INVALID_ARGUMENT if either argument is NULL. No transport I/O. Unregister all copies before destroy.

`write(userdata, frame)`: exact native-endian S16 audio, 1–1024 sample frames, same Hz/channels as start, correct byte length, no video geometry. FVM_OK copies the whole block (caller may overwrite data on return), FVM_INVALID_ARGUMENT for bad geometry, FVM_NOT_FOUND while opening/full/stopping/stopped (no bytes admitted), FVM_ERROR after terminal failure. Timestamp is not transmitted. Queue has eight blocks including in-flight; it is not a physical output queue.

`stop(userdata)`: idempotent FVM_OK; cancels transport, clears pending blocks, does not await completion or acknowledge physical playback, preserves terminal failure. Cannot resume or reopen. Never call callbacks after destroy.

Example: `output.write(output.userdata, &frame)` after READY; preserve an unaccepted block only while opening/full, and inspect status.
