# Microphone.setLoopBack

[Русский](MICROPHONE_SET_LOOP_BACK.ru.md) · [Microphone](AVM1_MICROPHONE.md) · [Paired player](STYX_RPC_PLAYER_MICROPHONE.md)

## Syntax (AS1/AS2 and AS3)

```actionscript
mic.setLoopBack([enable]);
```

Manages local monitoring of an already granted Microphone. `enable` is
an optional Boolean (default true); AVM1 coerces the supplied value to
Boolean. Returns undefined/void. A stale or wrong AVM1 Microphone
receiver does not change the current source. No native device open or
network transfer occurs inside the callback.

When a progressive output callback is installed, monitoring alone
requests capture at the current microphone rate. The VM owner processes
gain, optional available echo suppression and the monitor transform,
then starts or appends the common progressive PCM voice. Monitoring uses
the output selected by the host. A paired player using the explicit
`--microphone` and `--audioqueue` options uses only the authorized DisVM
VFS files for capture and playback. It does not open a local device as
a fallback. With no progressive output, monitoring alone does not demand
input. An input grant is still required.

Passing false stops the monitoring voice but leaves an independent
NetStream audio publication attached. Rate changes, capture withdrawal,
pause and movie replacement retire or restart the appropriate voice and
capture worker. PCM already acknowledged by an output queue may still
be heard; disabling monitoring does not reset unrelated voices. Capture
and playback backend latency is not specified. Use headphones for
physical monitoring; paired acoustic AEC is not yet established.

## Example

```actionscript
var mic = Microphone.get();
if (mic != null) {
    mic.setRate(44);
    mic.setGain(50);
    mic.setLoopBack(); // Start monitoring on the granted output.
}
// In a stop button action:
if (mic != null) mic.setLoopBack(false);
```

`Microphone.get()` is the AVM1/AS2 factory; in AS3 substitute
`Microphone.getMicrophone()` with the applicable scoped grant.
See the [launch steps](STYX_RPC_PLAYER_MICROPHONE.md#launch-option).
The [native wire test](../tests/styxrpc/player-microphone-wire.c)
executes AVM1 actions and verifies exact stereo PCM in a separate
provider, stop, pause/resume and the omitted default. This is a
deterministic sink test, not a physical audio acceptance.

[Monitor callback implementation](../src/standard/microphone_monitor.inc) ·
[Owner capture lifecycle](../src/styxrpc/player_microphone.c)
