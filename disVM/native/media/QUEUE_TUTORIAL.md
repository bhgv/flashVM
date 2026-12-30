# Tutorial: control one remote audio queue

[Русский](QUEUE_TUTORIAL.ru.md) · [Protocol](PLAYBACK_QUEUE.md) · [API](REFERENCE.md)

Use this when you need to buffer audio before starting playback, stop
without closing the device, or discard a backlog after a seek. The owner
of the DisVM namespace must grant the selected playback provider.

1. Build the [hosted PCM service](README.md#build-and-configuration) with
   SDL2 for a native device, or use the deterministic test provider.
2. Open the mounted `audioqueue` once with RDWR. Read its status: pause=1,
   queued=0. The sample geometry is part of this exact fid, not a separate path.
3. Stage up to 4096 bytes of complete S16LE frames. Check used for each
   transfer. Before commit the status still reports zero queued frames.
4. Commit by writing byte 1 at 2^62. Inspect queued_frames; resume with
   2^62+2. Pause with 2^62+1, clear with 2^62+3. Do not reset the staging offset.
5. Close instead of retrying an uncertain effect.

The runnable [Limbo source](tests/mounted_queue.b) uses exclusive seek/read/write
because the native runtime does not yet implement Sys.pread/pwrite. It tests
a deterministic 4096-byte FIFO, not actual sound. Its [wire fixture](tests/queue.c)
also tests the FlashVM client and refusal when full. Run in the configured
hosted build with matching native DisVM and Limbo:

```sh
ctest -R 'disvm-pcm-queue' --output-on-failure
```

Expected: C wire, legacy absence, Limbo interpreter and JIT all pass.
The real SDL dummy check is `ctest -R disvm-pcm-sdl-dummy`. Dummy is not a
physical device. Use only one owner per fid. No new SWF interface is implied.
