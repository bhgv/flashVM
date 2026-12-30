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

stream: live capture stream; frames: 1–4096 sample frames; destination: caller-owned aligned native short array; capacity_values: array length in total channel values (at least frames*channels); out_frame: required output, cleared on every failure, borrows destination on success. [FVM_OK](../include/flashvm/flashvm.h#L44) yields an audio frame with exact geometry and no timestamp; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad input, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) after stop, [FVM_ERROR](../include/flashvm/flashvm.h#L45) on failed/short/canceled transfer, retiring the fid. Do not consume destination on failure. May wait, serialize on I/O worker.

[Example and platform constraints](STYX_RPC_PCM.md) · [Executable test](../../disVM/native/media/TUTORIAL.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `fvm_styxrpc_pcm_recv` | function | [include/flashvm/styxrpc_pcm.h:49](../include/flashvm/styxrpc_pcm.h#L49) |
<!-- source-links:end -->
