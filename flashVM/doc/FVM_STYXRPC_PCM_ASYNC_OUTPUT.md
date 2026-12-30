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

[FVM_OK](../include/flashvm/flashvm.h#L44) assigns struct_size, userdata, write and stop (the audio-only frame contract). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) if either argument is NULL. No transport I/O. Unregister all copies before destroy.

`write(userdata, frame)`: exact native-endian S16 audio, 1–1024 sample frames, same Hz/channels as start, correct byte length, no video geometry. [FVM_OK](../include/flashvm/flashvm.h#L44) copies the whole block (caller may overwrite data on return), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad geometry, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) while opening/full/stopping/stopped (no bytes admitted), [FVM_ERROR](../include/flashvm/flashvm.h#L45) after terminal failure. Timestamp is not transmitted. Queue has eight blocks including in-flight; it is not a physical output queue.

`stop(userdata)`: idempotent [FVM_OK](../include/flashvm/flashvm.h#L44); cancels transport, clears pending blocks, does not await completion or acknowledge physical playback, preserves terminal failure. Cannot resume or reopen. Never call callbacks after destroy.

Example: `output.write(output.userdata, &frame)` after READY; preserve an unaccepted block only while opening/full, and inspect status.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcmAsync` | struct | [src/styxrpc/pcm_async.c:28](../src/styxrpc/pcm_async.c#L28) |
| `fvm_styxrpc_pcm_async_output` | function | [include/flashvm/styxrpc_pcm_async.h:60](../include/flashvm/styxrpc_pcm_async.h#L60) |
<!-- source-links:end -->
