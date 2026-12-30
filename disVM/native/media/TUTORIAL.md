# Tutorial: mount an audio device in DisVM

[Русский](TUTORIAL.ru.md) · [Overview](README.md) · [C API](REFERENCE.md)

Use the source-only [Limbo application](tests/mounted.b) and
[launcher](tests/mounted.py). This reproduces the route without a sound
card or microphone: the backend emits bytes 0..255 repeatedly and validates
the submitted bytes. It is a test of the device service, not a sound demo.

1. Build the hosted StyxRPC SDK and native Linux64 DisVM, including its
   matching bootstrap Limbo compiler. Install the SDK; note its prefix.
2. In an empty build directory configure the device CMake project:

   ```sh
   cmake /path/to/flashVM/disVM/native/media \
     -DDVM_MEDIA_HOSTED=ON -DCMAKE_PREFIX_PATH=/path/to/sdk \
     -DDVM_MEDIA_DISVM=/path/to/build-disvm/disvm \
     -DDVM_MEDIA_LIMBO=/path/to/build-disvm/bootstrap/limbo-bootstrap
   cmake --build .
   ctest --output-on-failure
   ```

3. CTest builds the Limbo source with the bootstrap compiler at runtime.
   The launcher starts a separate C provider process, delegates a socket
   pair, mounts it at `/media` with `--raw`, and runs each VM mode.
   Look for `PASS mounted PCM capture and playback` (use `ctest -V`).
4. The Limbo application reads `/media/audioctl`, opens `/media/audio`
   twice (OREAD / OWRITE), reads chunks of 257 bytes, verifies continuity
   and writes them back. The ordinary Sys descriptors retain their cursors.
   The provider verifies exact frame counts and closes.

For physical hardware select the [PCM command](reference/device.md)
and have the host delegate a connected descriptor. Mount with
`disvm --styx-mount-fd FD --raw --at /media -- application.dis`.
Do not run the test waveform application on real output: it expects a fake
driver's exact byte sequence and is not an audio monitor. Use a real audio
source that matches the negotiated PCM format. Do not assume a default
guest path or fall back to a native sound device from the guest.
