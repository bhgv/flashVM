# Authored SWF sound in the DisVM-paired player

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
   an authored event sound on its first frame). Pause/resume the player
   using its existing playback controls. A script StopSounds/stopAllSounds
   clears every current event voice and requests a remote queue clear.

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
  is checked at owner safe points with a maximum requested wait of 10 ms.
- On movie replacement, the old worker is cancelled and its exact fid
  retired before another device open. Until retirement completes, the new
  movie may prepare bounded voices but cannot send them to the old fid.
  Shutdown cancels before closing the session and joins after transport
  shutdown.

## Verification and limits

The controller test uses a real in-memory SWF, existing mixer and a
deterministic worker double: original PCM, SyncNoMultiple while a mixer
voice is active, full refusal, pause, StopSounds, generation change, sticky
failure, and interpreter/JIT. The independent DisVM native media tests
exercise the real DQP1 client/worker wire protocol and SDL dummy provider.
Neither test measures physical presentation time.

This is the authored event-sound slice, not full AIR multimedia support.
Per-sound Stop/NoMultiple currently concern live mixer voices; an already
mixed or queued tail is not selectively removed or counted. StopSounds
clears the whole queue asynchronously. Linked script Sound, progressive
and root/child timeline streams, completion at device presentation time,
clock synchronization, loopback/AEC and physical platform acceptance
remain open. Hardware may have buffered samples outside the DQP1 FIFO.
