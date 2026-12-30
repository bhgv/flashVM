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
that exact fid. With both explicit grants, the progressive mixer now supports
[AVM1/AS2 monitoring](MICROPHONE_SET_LOOP_BACK.md) without a NetStream:

```sh
flashvm_styx_player --fd "$FD" --microphone devices/audio devices/audioctl 48000 2   --audioqueue devices/audioqueue 48000 2
```

```actionscript
var mic = Microphone.get();
if (mic != null) {
    mic.setRate(44);
    mic.setLoopBack(true);
    // Later: mic.setLoopBack(false);
}
```

The source is converted to the requested mono clock, then the common
progressive mixer sends playback through the separately authorized DQP1
queue. Without a progressive output binding, loopback alone does not demand
capture. Use headphones during physical loopback: this path has no acoustic
echo-reference signal from the remote DAC. AVM2 URL-scoped capture remains
a separate existing API not wired by the launch option.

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
  provider must honor cancellation/disconnect. Ordinary open/clunk attempts
  use the configured RPC deadline on the worker; cancel can race admission,
  but an acquired fid is closed before the attempt returns. A server may
  acknowledge Tclunk before its deferred callback returns. Before a new
  capture the worker checks the optional retirement observation: exactly
  one byte at offset 128 on the explicit ctl path, 0 = retiring, 1 = idle.
  Poll every 10 ms for up to 1000 ms, without opening data twice; individual
  RPC deadlines can add to the budget. A first EOF indicates an older
  provider with no fence; it is still supported but may refuse a racing
  exclusive reopen. A malformed status, refusal or timeout fails closed.
- An absent/refused device, inconsistent metadata, failed read or queue
  overrun revokes the source for that movie; no transparent retry or replay.
  A deliberately paused stream can start afresh on renewed demand. A new
  movie may try the configured resource again.

## Verification and limits

The native media CTest suite includes a separate-process real StyxRPC
provider using known S16 stereo samples. It checks downmix, fractional
sample count, control mismatch, blocked read cancellation and terminal
overrun, delayed Topen cancellation and reopening after a delayed provider
close. The new `flashvm_tests_paired_microphone_wire` executes real AVM1
monitoring actions in both supported execution modes. Two 441-frame stereo
capture blocks per opening reach an independent DQP1 sink after mono
conversion, followed by pause, reopen and disable. Equal-rate channel
conversion does not retain an unnecessary final lookahead sample. A separate unit test with VM/reader doubles tests the exact
controller: rate change, reload during a callback, pause, no premature
join, delivery budget and withdrawal. This is not physical-device acceptance. No receive-side codec,
device timestamp, physical playback clock, enhanced AEC reference,
AVM2-scoped binding or Windows/macOS/Android paired launch acceptance is
established by these tests. The standalone frontend is unchanged.
