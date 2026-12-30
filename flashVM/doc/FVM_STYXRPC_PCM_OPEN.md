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

session: attached DisVM-selected Styx client, borrowed during open; data/control: distinct nonempty relative paths on it, borrowed during open; direction: FVM_STYX_PCM_CAPTURE or FVM_STYX_PCM_PLAYBACK; rate: 8000–192000 Hz, channels: 1 or 2. stop/state: optional borrowed callback/argument through close; out: nonnull pointer cleared on admission. FVM_OK transfers stream ownership; the exact opened fid retains the client. FVM_INVALID_ARGUMENT for invalid inputs, FVM_UNSUPPORTED for mismatched control/format, FVM_NOT_FOUND or FVM_ERROR for service refusal/failure/cancellation, FVM_OUT_OF_MEMORY for allocation failure. No implicit default or native fallback. May wait; call on host I/O worker.

[Example and platform constraints](STYX_RPC_PCM.md) · [Executable test](../../disVM/native/media/TUTORIAL.md)
