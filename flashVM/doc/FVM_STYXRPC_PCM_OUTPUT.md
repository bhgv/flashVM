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

stream: live playback stream, borrowed through table lifetime; out: required result cleared on failure. [FVM_OK](../include/flashvm/flashvm.h#L44) installs write (same as send) and stop (idempotent close of fid, not proof of remote effect after disconnect); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid stream or output; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) if retired. Publication itself performs no I/O. Call callbacks only on a host I/O worker, serialized; unregister before closing stream. Stop is destructive, no implicit reopen.

[Example and platform constraints](STYX_RPC_PCM.md) · [Executable test](../../disVM/native/media/TUTORIAL.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `fvm_styxrpc_pcm_output` | function | [include/flashvm/styxrpc_pcm.h:63](../include/flashvm/styxrpc_pcm.h#L63) |
<!-- source-links:end -->
