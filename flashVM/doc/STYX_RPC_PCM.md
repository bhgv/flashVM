# PCM through an authorized DisVM VFS mount

[Русский](STYX_RPC_PCM.ru.md) · [Device service](../../disVM/native/media/README.md) ·
[C API index](API_INDEX.md) · [R54 roadmap](AIR_COMPATIBILITY_ROADMAP.md)

The existing StyxRPC session selected by the host can now carry PCM to/from
the [audio device tree](../../disVM/native/media/README.md#file-contract).
The host passes the two relative paths returned by its DisVM mount policy.
No native device, local file, alternate transport or default path is opened.
Fixed canonical S16LE metadata is confirmed before a data fid opens. This
is a format check, not a second grant mechanism. The client owns its exact
fid and uses ordinary positional VFS operations and their cancellation.
It converts between wire S16LE and FlashVM's native `short` representation.

The adapter builds in the existing `FVM_ENABLE_STYXRPC=ON` FlashVM library.
It supports capture and playback via independent one-direction fids. The
open, transfer and close calls are synchronous and may block; the host must
run them on a serialized I/O worker. Do not call them on the rendering/UI
owner or inside an ActionScript event callback. An optional stop predicate is checked before ctl/data admission and after
data open; ctl/data reads and writes are cancellable. It is borrowed until
close. Ordinary open/clunk attempts run to the configured RPC deadline on
the I/O worker; an acquired data fid is retired even if stop races admission.
A canceled operation does not leave a detached client-side clunk job. A failed, short or canceled data operation retires the fid and
returns an error; no automatic replay. Retire on connection loss and close
your own stream. Clunk is best effort on a disconnected link.

## Example

In this fragment `session`, `inputfile`, and `ctlfile` are already
authorized on the DisVM mount. They are **not** host OS file names.
Use the rate/channel geometry specified by that mount. Run on a native
I/O thread. The example captures one block and checks the result; it
does not implicitly enable microphone permission or audio hardware.

```c
#include "flashvm/styxrpc_pcm.h"

FVM_StyxPcm *capture = 0;
short samples[512];
FVM_MediaFrame frame;
FVM_Result status = fvm_styxrpc_pcm_open(session, inputfile, ctlfile,
    FVM_STYX_PCM_CAPTURE, 48000, 1, stop, state, &capture);
if (status == FVM_OK)
{
    status = fvm_styxrpc_pcm_recv(capture, 512, samples, 512, &frame);
    if (status == FVM_OK)
    {
        /* Copy/hand off the captured frame before the storage is reused.
         * Feed the existing microphone path on the FlashVM owner. */
    }
    fvm_styxrpc_pcm_close(capture);
}
```

See [fvm_avm1_microphone_frame](FVM_AVM1_MICROPHONE_FRAME.md) for owner-side
publication. The [paired player microphone](STYX_RPC_PLAYER_MICROPHONE.md) now owns
the capture queue, demand and generation lifetime, format conversion and
owner handoff. This low-level API does not automatically start a capture thread. In the playback direction
[`fvm_styxrpc_pcm_output`](../include/flashvm/styxrpc_pcm.h#L68) supplies the existing synchronous
[`FVM_MediaOutput`](../include/flashvm/multimedia.h#L80) callbacks for a worker-based host. The stop callback
clunks the exact fid and makes further writes fail; it cannot reopen a
possibly revoked grant. Do not bind it directly to the synchronous VM
owner in a way that blocks execution.

For a nonblocking owner use the [asynchronous PCM output adapter](STYX_RPC_PCM_ASYNC.md). It copies a bounded queue and reports transport acknowledgement, not physical playback.

## Reference

- [fvm_styxrpc_pcm_open](FVM_STYXRPC_PCM_OPEN.md)
- [fvm_styxrpc_pcm_recv](FVM_STYXRPC_PCM_RECV.md)
- [fvm_styxrpc_pcm_send](FVM_STYXRPC_PCM_SEND.md)
- [fvm_styxrpc_pcm_output](FVM_STYXRPC_PCM_OUTPUT.md)
- [fvm_styxrpc_pcm_close](FVM_STYXRPC_PCM_CLOSE.md)

The code is tested over real separate-process ordinary StyxRPC with a fake
device: format mismatch, nonexistent path, exact native frames, existing
output callbacks, stop, cancellation, no automatic retry. See
[device build and tests](../../disVM/native/media/TUTORIAL.md). This tests
the actual adapter source; its object also builds in the normal FlashVM
CMake 3.10 C89 configuration (optional codecs and graphics disabled).
The [paired microphone/monitoring test](STYX_RPC_PLAYER_MICROPHONE.md) and
[paired sound mixer](STYX_RPC_PLAYER_AUDIO.md) separately exercise SWF
integration. Scoped AVM2 capture, isolation from every standalone frontend, camera,
keyboard/mouse/touch and physical acceptance remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_MediaOutput` | struct | [include/flashvm/multimedia.h:80](../include/flashvm/multimedia.h#L80) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_STYX_PCM_CAPTURE` | macro / define | [include/flashvm/styxrpc_pcm.h:14](../include/flashvm/styxrpc_pcm.h#L14) |
| `FVM_StyxPcm` | struct | [src/styxrpc/pcm.c:18](../src/styxrpc/pcm.c#L18) |
| `fvm_styxrpc_pcm_close` | function | [include/flashvm/styxrpc_pcm.h:77](../include/flashvm/styxrpc_pcm.h#L77) |
| `fvm_styxrpc_pcm_open` | function | [include/flashvm/styxrpc_pcm.h:36](../include/flashvm/styxrpc_pcm.h#L36) |
| `fvm_styxrpc_pcm_output` | function | [include/flashvm/styxrpc_pcm.h:68](../include/flashvm/styxrpc_pcm.h#L68) |
| `fvm_styxrpc_pcm_recv` | function | [include/flashvm/styxrpc_pcm.h:49](../include/flashvm/styxrpc_pcm.h#L49) |
| `fvm_styxrpc_pcm_send` | function | [include/flashvm/styxrpc_pcm.h:59](../include/flashvm/styxrpc_pcm.h#L59) |
<!-- source-links:end -->
