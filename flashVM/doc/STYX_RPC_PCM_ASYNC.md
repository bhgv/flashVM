# Asynchronous PCM output through DisVM VFS

[Русский](STYX_RPC_PCM_ASYNC.ru.md) · [Synchronous PCM](STYX_RPC_PCM.md) ·
[Paired microphone](STYX_RPC_PLAYER_MICROPHONE.md) ·
[Device tutorial](../../disVM/native/media/TUTORIAL.md)

An owner such as a FlashVM player or native frontend must not wait for a
slow StyxRPC output request while executing ActionScript or presenting a
frame. This adapter supplies the existing [`FVM_MediaOutput`](../include/flashvm/multimedia.h#L80) table backed by
a bounded, native, cancellable writer, using the same authorized PCM fid
as the synchronous adapter. It does not open a local OS device.

The writer verifies the exact selected control and data files in the
DisVM namespace. It accepts PCM S16 native-endian, 8000–192000 Hz and
one or two channels, with up to 1024 sample frames per write. A complete
block is copied or rejected. Up to eight blocks (including the in-flight
block) fit in the fixed queue; the owner never waits for space or a wire
operation. A queue-full refusal leaves the input unconsumed.
The queue may open asynchronously, so wait for READY before submitting.
The worker owns the exact data fid and converts to little-endian wire PCM.

## Tutorial: feed a bounded native output

Assume the host already has an authorized StyxRPC session and explicit
relative `data` and `ctl` paths as in the
[device mounting tutorial](../../disVM/native/media/TUTORIAL.md). These
are borrowed session credentials, not names of local devices. Request
exactly the sample rate and channels of that mount.

```c
#include "flashvm/styxrpc_pcm_async.h"

FVM_StyxPcmAsync *queue = NULL;
FVM_MediaOutput output;
FVM_StyxPcmAsyncStatus state;

if (fvm_styxrpc_pcm_async_start(session, data, ctl, 48000, 2,
    &queue) == FVM_OK)
{
    fvm_styxrpc_pcm_async_output(queue, &output);
    /* In successive owner turns, poll status and produce native PCM
       only when there is data to submit. No blocking wait. */
    if (fvm_styxrpc_pcm_async_status(queue, &state) == FVM_OK &&
        state.state == FVM_STYX_PCM_ASYNC_READY)
    {
        /* frame: at most 1024 sample frames, native S16 interleaved.
           On FVM_NOT_FOUND keep the unaccepted block for a later turn.
           On FVM_ERROR discontinue this stream; do not replay. */
        FVM_Result submitted = output.write(output.userdata, &frame);
        /* The host handles submitted and retains only unaccepted data. */
    }
    /* On shutdown or explicit cancellation: */
    output.stop(output.userdata);
    /* Retire callbacks. Join outside AS, after finished or session shutdown. */
    fvm_styxrpc_pcm_async_destroy(queue);
}
```

The example shows the lifecycle; it is not a full owner event loop. Do not
poll in a busy loop, call destroy from a live ActionScript callback, or
submit the same block again after [FVM_OK](../include/flashvm/flashvm.h#L44). The stop callback is nonblocking
and retires the whole transport stream (not a pause/resume command).
A new stream requires a deliberate new start. Failed/stopped streams
never switch to another endpoint.

## What acknowledgement means

`pending_frames` counts accepted frames whose entire StyxRPC send has
not yet been acknowledged. Acknowledgement can mean samples queued at
the remote driver rather than physically played. It is **not** a
`FVM_AudioQueueBackend.queued` implementation, audible position,
latency measurement, physical drain or echo-cancellation reference.
Physical pause/clear and a per-stream remotely observed presentation clock
are still needed to attach the entire SWF mixer correctly. This API has not
yet wired the automatic paired player's mixer.

## Reference

- [fvm_styxrpc_pcm_async_start](FVM_STYXRPC_PCM_ASYNC_START.md)
- [fvm_styxrpc_pcm_async_output](FVM_STYXRPC_PCM_ASYNC_OUTPUT.md)
- [fvm_styxrpc_pcm_async_status](FVM_STYXRPC_PCM_ASYNC_STATUS.md)
- [fvm_styxrpc_pcm_async_destroy](FVM_STYXRPC_PCM_ASYNC_DESTROY.md)

Availability: in the `flashvm` library with OS ports,
`FVM_ENABLE_STYXRPC=ON` and a compatible SDK. Thread, mutex, condition
and cancellation use existing Linux/macOS/Windows/Android ports.
Current build/tests on Linux use
CMake 3.10; Windows/macOS/Android paired playback and physical sound
remain acceptance tasks. Tests use actual copied S16 samples and a
separate StyxRPC fixture, including refused geometry, queue-full
backpressure, exact cancellation and terminal device/connection errors.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AudioQueueBackend` | struct | [include/flashvm/swf_sound_output.h:18](../include/flashvm/swf_sound_output.h#L18) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_STYX_PCM_ASYNC_READY` | enum constant | [include/flashvm/styxrpc_pcm_async.h:24](../include/flashvm/styxrpc_pcm_async.h#L24) |
| `FVM_StyxPcmAsync` | struct | [src/styxrpc/pcm_async.c:28](../src/styxrpc/pcm_async.c#L28) |
| `FVM_StyxPcmAsyncStatus` | struct | [include/flashvm/styxrpc_pcm_async.h:33](../include/flashvm/styxrpc_pcm_async.h#L33) |
| `fvm_styxrpc_pcm_async_destroy` | function | [include/flashvm/styxrpc_pcm_async.h:75](../include/flashvm/styxrpc_pcm_async.h#L75) |
| `fvm_styxrpc_pcm_async_output` | function | [include/flashvm/styxrpc_pcm_async.h:60](../include/flashvm/styxrpc_pcm_async.h#L60) |
| `fvm_styxrpc_pcm_async_start` | function | [include/flashvm/styxrpc_pcm_async.h:47](../include/flashvm/styxrpc_pcm_async.h#L47) |
| `fvm_styxrpc_pcm_async_status` | function | [include/flashvm/styxrpc_pcm_async.h:67](../include/flashvm/styxrpc_pcm_async.h#L67) |
<!-- source-links:end -->
