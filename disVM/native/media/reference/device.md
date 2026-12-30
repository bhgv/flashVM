# disvm-pcm-device

[Русский](device.ru.md) · [API](../REFERENCE.md) · [Tutorial](../TUTORIAL.md)

```sh
disvm-pcm-device FD oss|sdl DEVICE RATE CHANNELS capture|playback|both
```

POSIX hosted command (UNIX except Android). Build `DVM_MEDIA_HOSTED=ON`
and enable the corresponding driver. `FD`: nonnegative inherited connected
Styx stream descriptor, already granted by the launcher (consumed by the
server). `oss`: selected host path such as `/dev/dsp`. `sdl`: SDL device
name, or `-` to explicitly select its default. `RATE`: 8000–192000 Hz;
`CHANNELS`: 1 or 2. Last argument grants capture, playback or both as
separate opens. No defaults, discovery, listener or local fallback.
The server blocks until disconnect, then cancels deferred I/O, joins
workers and releases devices. If SDL is selected it initializes the audio
subsystem and quits it at exit. Exit 2 for invalid arguments, 1 for an
unavailable adapter or server startup failure, 0 after a serving session
ends (not a guarantee that every request succeeded). Opening physical
audio occurs at Topen, so startup alone does not establish device presence.

Example (fd 7 already connected by an authorized launcher):

```sh
disvm-pcm-device 7 oss /dev/dsp 48000 2 playback
```

The other endpoint can be mounted into DisVM with `--raw --at /media`.
See [file contract](../README.md#file-contract) and [fixture](../tests/mounted.py).
