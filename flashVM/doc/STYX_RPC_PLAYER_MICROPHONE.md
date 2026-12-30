# Microphone in the DisVM-paired FlashVM player

[Русский](STYX_RPC_PLAYER_MICROPHONE.ru.md) · [PCM API](STYX_RPC_PCM.md) ·
[DisVM device tutorial](../../disVM/native/media/TUTORIAL.md) · [R54](AIR_COMPATIBILITY_ROADMAP.md)

The native paired player (Unix, currently exercised on Linux) connects its
existing Flash microphone publication interface to a host-selected DisVM/VFS
resource. FlashVM need not access any physical capture device. DisVM decides
what the resource contains, which process may open it, and its location.
An absent option leaves the paired microphone unregistered. There is no
implicit local microphone, default remote path or automatic fallback.

## Launch option

```text
flashvm_styx_player --fd FD --microphone DATA CTL RATE CHANNELS
```

The option also works with the existing `--listen`, `--connect` and
`--daemon` transport forms; it is incompatible with FlashVM-to-FlashVM
`--peer`. For the daemon, each DisVM connection gets a fresh controller.

| Argument | Meaning |
| --- | --- |
| DATA | Relative path to the authorized PCM capture file in the attached VFS, e.g. `devices/audio`. |
| CTL | Distinct relative path to its canonical metadata, e.g. `devices/audioctl`. |
| RATE | Exact source rate, decimal integer 44100–192000 Hz. |
| CHANNELS | Exact source channel count, 1 or 2. |

These example paths are not defaults. Mount and delegate the device first
using the [device tutorial](../../disVM/native/media/TUTORIAL.md).
For a mount exposing `devices/audio` and `devices/audioctl` at 48000 Hz
stereo, launch on the connected descriptor supplied by the existing paired
launcher:

```sh
flashvm_styx_player --fd "$FD" --microphone devices/audio devices/audioctl 48000 2
```

The guest can enumerate the AVM1 microphone through the existing
`Microphone.get()` / `Microphone.names` interface. The displayed source
label does not prove that the hardware is available. The first demand for
capture (e.g. active NetStream microphone publication) opens the selected
files, verifies their canonical format and grant direction, then reads from
that exact fid. The paired player does not yet install a local monitoring
mixer; `setLoopBack(true)` alone therefore does not start paired capture.
The AVM2 URL-scoped grant is a separate existing API and is not wired by
this launch option.

## Scheduling and lifetime

- A native reader owns the fid, reads approximately 10 ms of PCM at a time,
  converts S16LE to native S16 and downmixes stereo to mono. A continuous
  rational box filter maps the source clock to 5512, 11025, 22050 or
  44100 Hz; fractional phase survives block boundaries.
- The owner receives copied blocks from a fixed 32-block queue, serviced
  while capture is active. Each poll delivers at most four blocks and
  checks the movie generation, running state and requested rate. The
  reader never touches a VM pointer. Physical sample timestamps are not
  supplied; the existing microphone path estimates receipt time.
- Pause, rate change, no demand and SWF replacement cancel the reader;
  retiring workers are not joined until they have exited, except on
  session shutdown after transport shutdown. No old PCM is delivered to
  the new movie. The VFS client retires the canceled fid; the remote
  provider must honor cancellation/disconnect.
- An absent/refused device, inconsistent metadata, failed read or queue
  overrun revokes the source for that movie; no transparent retry or replay.
  A deliberately paused stream can start afresh on renewed demand. A new
  movie may try the configured resource again.

## Verification and limits

The native media CTest suite includes a separate-process real StyxRPC
provider using known S16 stereo samples. It checks downmix, fractional
sample count, control mismatch, blocked read cancellation and terminal
overrun. A separate unit test with VM/reader doubles tests the exact
controller: rate change, reload during a callback, pause, no premature
join, delivery budget and withdrawal. This is not physical-device acceptance. No receive-side codec,
device timestamp, remote playback queue, enhanced AEC reference,
AVM2-scoped binding or Windows/macOS/Android paired launch acceptance is
established by these tests. The standalone frontend is unchanged.
