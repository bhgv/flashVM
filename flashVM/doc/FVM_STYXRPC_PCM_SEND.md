# fvm_styxrpc_pcm_send

[Русский](FVM_STYXRPC_PCM_SEND.ru.md) · [API](STYX_RPC_PCM.md)

Submit an exact native PCM frame.

## Syntax

```c
#include "flashvm/styxrpc_pcm.h"

FVM_Result fvm_styxrpc_pcm_send(FVM_StyxPcm *stream, const FVM_MediaFrame *frame);
```

Library: `flashvm` (`FVM_ENABLE_STYXRPC=ON`).

## Contract

stream: live playback stream; frame: borrowed contiguous native signed-16-bit interleaved audio, samples 1–4096 frames, channels/rate exactly opened geometry, size=samples*channels*2, width/height/stride zero. Converts to S16LE. FVM_OK means bytes acknowledged, not audible or drained. FVM_INVALID_ARGUMENT for geometry, FVM_NOT_FOUND after stop, FVM_ERROR on failure/short/cancel; retire fid without replay. May wait; serialize on I/O worker.

[Example and platform constraints](STYX_RPC_PCM.md) · [Executable test](../../disVM/native/media/TUTORIAL.md)
