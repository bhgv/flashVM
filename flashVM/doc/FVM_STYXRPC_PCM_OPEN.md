# fvm_styxrpc_pcm_open

[Русский](FVM_STYXRPC_PCM_OPEN.ru.md) · [API](STYX_RPC_PCM.md)

Open exact authorized PCM path.

## Syntax

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_open(struct StyxClient *session, const char *data,
    const char *control, unsigned direction, unsigned rate, unsigned channels,
    FVM_StyxPcmStop stop, void *state, FVM_StyxPcm **out);
```

Library: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Contract

session: attached DisVM-selected Styx client, borrowed during open; data/control: distinct nonempty relative paths on it, borrowed during open; direction: [FVM_STYX_PCM_CAPTURE](../include/flashvm/styxrpc_pcm.h#L14) or [FVM_STYX_PCM_PLAYBACK](../include/flashvm/styxrpc_pcm.h#L15); rate: 8000–192000 Hz, channels: 1 or 2. stop/state: optional borrowed callback/argument through close; out: nonnull pointer cleared on admission. [FVM_OK](../include/flashvm/flashvm.h#L44) transfers stream ownership; the exact opened fid retains the client. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid inputs, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for mismatched control/format, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) or [FVM_ERROR](../include/flashvm/flashvm.h#L45) for service refusal/failure/cancellation, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for allocation failure. No implicit default or native fallback. May wait; call on host I/O worker.

The stop predicate is checked before admission and after data open. The ordinary open/clunk attempts can wait for the configured RPC deadline even when cancellation is requested. Read/write transfers remain cancellable; an acquired data fid is retired before returning cancellation.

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
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_STYX_PCM_CAPTURE` | macro / define | [include/flashvm/styxrpc_pcm.h:14](../include/flashvm/styxrpc_pcm.h#L14) |
| `FVM_STYX_PCM_PLAYBACK` | macro / define | [include/flashvm/styxrpc_pcm.h:15](../include/flashvm/styxrpc_pcm.h#L15) |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `FVM_StyxPcmStop` | callback typedef | [include/flashvm/styxrpc_pcm.h:20](../include/flashvm/styxrpc_pcm.h#L20) |
| `fvm_styxrpc_pcm_open` | function | [include/flashvm/styxrpc_pcm.h:36](../include/flashvm/styxrpc_pcm.h#L36) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
