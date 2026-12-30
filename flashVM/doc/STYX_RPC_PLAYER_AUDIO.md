# Authored, linked, progressive and timeline SWF sound in the DisVM-paired player

[Русский](STYX_RPC_PLAYER_AUDIO.ru.md) · [Player](STYX_RPC_PLAYER.md) ·
[DQP1 API](STYX_RPC_PCM_QUEUE.md) · [Worker API](STYX_RPC_PCM_QUEUE_WORKER.md) ·
[Provider](../../disVM/native/media/PLAYBACK_QUEUE.md)

The paired player uses the existing native SWF event mixer over an explicitly
delegated DisVM VFS playback file. No SDL/ALSA/OS playback device is opened by
FlashVM on this route. The DisVM provider selects the actual output device;
the standalone player and its audio backend are unchanged.

## Try it

1. Follow the [DisVM device tutorial](../../disVM/native/media/TUTORIAL.md)
   to mount and delegate a DQP1-capable provider. A legacy audio-only
   provider does not implement the queue protocol.
2. With the paired launcher supplying a connected descriptor, use e.g.:

   ```sh
   flashvm_styx_player --fd "$FD" --audioqueue media/audioqueue 44100 1
   ```

   The relative path is an example, not a default. Use the actual path
   exported by the complementary DisVM mount and its exact format.
3. Upload and start a SWF containing DefineSound/StartSound (for example
   an authored event sound on its first frame), or a root/sprite timeline
   containing supported SoundStreamHead/SoundStreamBlock controls. Pause/resume the player
   using its existing playback controls. A script StopSounds/stopAllSounds
   clears every current voice and requests a remote queue clear.

| Argument | Contract |
| --- | --- |
| PATH | Relative, nonempty path, no empty, dot or parent components. |
| RATE | Decimal 8000–192000 Hz, exact provider output rate. |
| CHANNELS | 1 or 2, native signed 16-bit samples converted to wire S16LE. |

Also available with `--listen`, `--connect` and `--daemon`; not with
FlashVM-to-FlashVM `--peer`. Can be combined with `--microphone`. Omitting
the option disables this output path; no implied device grant.

## Owner and worker contract

- Only an accepted movie generation receives its mixer callback and
  StopSounds binding. A failed candidate does not clear the active movie.
  An entered event snapshots its sound and clip profile into native storage.
- The owner mixes at most 64 voices under a 32 MiB retained storage ceiling.
  It converts rates/channels through the existing mixer and uses the
  provider's exact rate and channels. The remote software FIFO target is
  the smaller of 50 ms and its reported capacity; each block is at most
  4096 bytes. Native PCM is retained until SEND receives a result.
- One worker operation is admitted at a time. A confirmed full refusal
  keeps the same PCM block, waits for sufficient reported room and retries
  without advancing the mixer again. An uncertain effect cancels the fid,
  silences this movie and never replays or falls back to local audio.
- Player pause/resume is sent as an acknowledged DQP1 control; all-voice
  stop discards prepared PCM and orders CLEAR after any older in-flight SEND.
  Paused/idle workers do not repeatedly query the queue. An active worker
  is checked at owner safe points with a maximum requested wait of 10 ms, or half a block at high rates (minimum 1 ms).
- On movie replacement, the old worker is cancelled and its exact fid
  retired before another device open. Until retirement completes, the new
  movie may prepare bounded voices but cannot send them to the old fid. A successful old device open is followed by the worker’s ordinary bounded clunk attempt before its finished status is published; no detached deferred cleanup races the new open.
  Shutdown cancels before closing the session and joins after transport
  shutdown.

## Sound from ActionScript

A dictionary sound exported under the linkage name `linked` can use the
ordinary AVM1 API:

```actionscript
var sound:Sound = new Sound();
sound.attachSound("linked");
sound.setVolume(50);
sound.onSoundComplete = function() { trace("linked sound dequeued"); };
sound.start(0, 1);
```

START, STOP, matrix/volume/pan, position and peaks use the existing mixer.
Finite and progressive PCM already supplied by the script API can also be
mixed; this route adds no file or device opening APIs. Position and peaks describe the mixed
cursor, not the DAC.

### Progressive PCM
The paired controller registers the existing streaming Sound provider:
START opens a native voice, APPEND feeds the same numeric instance and an
APPEND with stream_open cleared seals it (including an empty end marker).
Consumed source PCM is compacted; the retained storage ceiling covers both
finite and progressive voices. A second progressive START for an instance
with a live progressive voice is rejected rather than ambiguously appending
to either voice. Stop the old voice first. An absent instance rejects APPEND.
When no PCM is playable, the controller does not manufacture silence just
to fill the FIFO. An unavailable remote queue never opens a local device.
This connects the native Sound producer contract. The AVM1 microphone
[monitoring route](STYX_RPC_PLAYER_MICROPHONE.md) now also has separate
provider-process coverage. AS3 SampleData, external sound loader and
NetStream publication still need their own paired acceptance. Equal-rate
channel conversion emits every available sample immediately; rate conversion
retains its interpolation lookahead until another sample or end marker.

### Completion
A fixed table holds at most 64 latest Sound tickets. For finite voices the
completion deadline is the mixed cursor (including an unacknowledged block)
plus the converted output duration. For progressive voices, each newly mixed
block updates the ticket only to that particular voice's last playable
frame, including resampler lookahead. Starvation is not completion. Once a
sealed voice retires, only confirmed FIFO dequeue up to its last contributed
frame completes the ticket, even if unrelated PCM is still queued. Only acknowledged SEND increases the submitted
cursor; submitted frames minus confirmed queued frames advance the dequeue
cursor. Neither mailbox admission nor mixing itself triggers
`onSoundComplete`. StopSounds, generation change and failure clear tickets
and clocks: an older SEND acknowledged after StopSounds is not credited to
the new playback. Selective STOP cancels matching tickets without removing
already mixed tails.

[Controller](../src/styxrpc/player_audio.c) · [Sound and tickets](../src/styxrpc/player_audio_script.c) · [Source-only SWF test](../tests/styxrpc/player-audio.c) · [End-to-end Styx test](../tests/styxrpc/player-audio-wire.c).

## Root and child MovieClip timeline audio
The existing importer retains decoded PCM for the sprite's SoundStreamHead/
SoundStreamBlock sequence. The paired owner accepts each **entered**
frame's block, with the imported seek/preroll information and original clip
routing. Contiguous blocks share the native resampler cursor; a new timeline
table, explicit navigation or a non-contiguous frame restarts only that
voice. Child stop/play holds/restores the cursor. Discontinuity or detach
drops future mixer samples, and StopSounds suppresses the rest of the
contiguous run until restart. Prepared/remote mixed tails are not selectively
recalled. The owner pins at most 64 timeline clips, reconciles attachment and
playback at safe points, and releases pins on detach or sealed voice
retirement. Generation retirement destroys the old context and clears the
slot table before any access to the new context. The same 32 MiB retained
mixer budget applies; no worker receives clip references or opens devices.

With `--audioqueue`, the paired launcher explicitly requests
[FVM_SWF_IMPORT_RETAIN_ROOT_STREAMS](SWF_ROOT_EX.md) on first root import. The
canonical root then uses the same validated frame PCM mechanism as sprites,
not the standalone desktop output. The strict public import defaults and
the explicit mute mode are unchanged. Invalid replacement does not retire
the current movie. With no grant, this new root policy is not enabled.
The 64-slot table includes the root if it has a timeline voice. The root
clock remains frame-driven, not a physical DAC clock: prepared/queued audio
can lag behind navigation and no future frames are produced speculatively.

[Controller](../src/styxrpc/player_audio_child.c) ·
[Sprite tests](../tests/styxrpc/player-audio-child.inc) ·
[Root admission and timeline test](../tests/styxrpc/player-audio-root.inc).

## Verification and limits

The controller test uses a real in-memory SWF, existing mixer and a
deterministic worker double: original PCM, SyncNoMultiple while a mixer
voice is active, full refusal, pause, StopSounds, generation change, sticky
failure, and interpreter/JIT. The independent DisVM native media tests
exercise the real DQP1 client/worker wire protocol and SDL dummy provider.
The real AVM1 Sound method test exercises attachSound/start/setVolume and onSoundComplete against controlled FIFO drainage, including selective stop and a stale SEND after StopSounds. The end-to-end test combines the actual SWF mixer, DQP1 worker and separate DisVM PCM tree process over a socket: 16 exact samples per movie, interpreter/JIT generations, old fid closed before new open. The progressive controller check refills a starved 22.05 kHz voice at 44.1 kHz
output, compares exact interpolated PCM while another voice contributes, and
checks the precise FIFO completion boundary, cancellation and stale APPEND.
The wire test also sends a progressive stream in two batches, with an empty
final APPEND, in both execution modes. None of these tests measures physical
presentation time. The five mixer horizon/progressive regressions and AVM1 external Sound
regression also pass. The AVM2 dynamic Sound regression is skipped in the
current build without its required fixture. The sprite test checks exact
PCM after stop/play, contiguous entry, explicit seek, detach and collection,
plus StopSounds suppression until explicit restart. The wire test includes
sprite PCM and retirement of an open child generation. Root coverage uses
the actual playback admission and frame tick, checks strict rejection
without the policy, malformed replacement, stop/play, seek and loop.
The separate DisVM process verifies eight opens and closes for authored,
sprite, root and progressive movies across interpreter/JIT. A delayed
provider close and nonblocking marker check prove that the worker has not
finished ahead of Tclunk (the earlier deferred implementation fails the
same check). Fifty repeat wire runs pass; the five native DQP1 client/worker
scenarios also pass, including failure and disconnect.

This is the authored, linked, progressive and timeline Sound slice, not full AIR multimedia support.
Per-sound Stop/NoMultiple currently concern live mixer voices; an already
mixed or queued tail is not selectively removed or counted. StopSounds
clears the whole queue asynchronously. Compressed-root/sprite codec acceptance, completion at device presentation time,
clock synchronization, paired acoustic AEC and physical platform acceptance
remain open. Hardware may have buffered samples outside the DQP1 FIFO.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_SWF_IMPORT_RETAIN_ROOT_STREAMS` | macro / define | [include/flashvm/movieclip.h:216](../include/flashvm/movieclip.h#L216) |
<!-- source-links:end -->
