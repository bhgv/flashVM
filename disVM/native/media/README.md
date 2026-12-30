# DisVM PCM device service

[Русский](README.ru.md) · [DisVM I/O authority](../../runtime/FLASHVM-IO-MODES.md) ·
[Run the mounted example](TUTORIAL.md) · [API index](REFERENCE.md)

[Controllable playback queue](PLAYBACK_QUEUE.md) · [Tutorial](QUEUE_TUTORIAL.md)

[RGBA8 camera over VFS](CAMERA.md) · [V4L2 provider and API](CAMERA.md#linux-v4l2-provider)

## Purpose

This service supplies microphone capture and sound output as ordinary files in
a namespace selected by DisVM. It is not a second permission manager or a
media decoder. The terminal or another authorized device host opens hardware
only through the selected provider. FlashVM in paired mode must consume the
mounted endpoints; standalone FlashVM retains its independent native adapters.
An [explicit FlashVM PCM C adapter](../../../flashVM/doc/STYX_RPC_PCM.md) is available;
the provider does not yet install FlashVM's mixer/microphone bindings itself.

```text
device host (OSS or SDL2)
        | per-open S16LE streams
        | audio, audioctl (ordinary deferred StyxRPC)
        v
DisVM VFS mount and its namespace policy
        |
        v
FlashVM paired resource adapters (remaining integration)
```

## Audit of Inferno and DisVM

Audited Inferno-OS-bhgv branch `experiment` at
[24e4623d6ea54b7f50798f5210e6615e853720cd](https://github.com/bhgv/Inferno-OS-bhgv/tree/24e4623d6ea54b7f50798f5210e6615e853720cd).
The existing [native DisVM](../README.md) is not a complete hosted Inferno:
it has ordinary VFS, Styx and terminal/event bridges, but no dedicated audio
device port. A camera byte fixture is not a capture driver. The upstream
device layer identifies the following candidates:

| Platform | Upstream evidence | Adaptation and outstanding work |
| --- | --- | --- |
| Linux | [OSS audio](https://github.com/bhgv/Inferno-OS-bhgv/blob/24e4623d6ea54b7f50798f5210e6615e853720cd/emu/Linux/audio-oss.c) | New per-open OSS implementation of the same public interface; exact signed little-endian PCM negotiation, nonblocking I/O and cancellation. Build and fake wire tested; actual OSS device untested. SDL2 for modern Linux sound systems. |
| Windows | [WinMM audio](https://github.com/bhgv/Inferno-OS-bhgv/blob/24e4623d6ea54b7f50798f5210e6615e853720cd/emu/Nt/audio.c) | Reuse the project's bundled SDL2 backend (rather than importing the legacy Inferno global device state); target and hardware tests pending. |
| macOS | No dedicated macOS capture/output driver found in the audited hosted tree. | SDL2/CoreAudio using the same PCM interface; build/device acceptance pending. |
| Android | [Android audio device](https://github.com/bhgv/Inferno-OS-bhgv/blob/24e4623d6ea54b7f50798f5210e6615e853720cd/emu/Android/devaudio_andr.c), [key](https://github.com/bhgv/Inferno-OS-bhgv/blob/24e4623d6ea54b7f50798f5210e6615e853720cd/emu/Android/key-andr.c), [window](https://github.com/bhgv/Inferno-OS-bhgv/blob/24e4623d6ea54b7f50798f5210e6615e853720cd/emu/Android/win-andr.c) | SDL2 audio through the existing NDK/activity lifecycle; input adapters to the existing terminal event bridge. Build, OS grants and device tests pending. |

The file names and format fields follow the common
[Inferno audio device](https://github.com/bhgv/Inferno-OS-bhgv/blob/24e4623d6ea54b7f50798f5210e6615e853720cd/emu/port/devaudio.c).
The new OSS source implements public OSS interfaces independently; no GPL
Inferno device source, global `Chan`, `QLock`, Draw or Tk code was copied
into the MIT provider. Inferno's upstream snapshot and licenses are unchanged.
The SDL2 source is the existing pinned project dependency, not a second SDL
copy or a dependency on an installed SDL. See [SDK wrapper](../../../external/sdl2/README.md).
No complete cross-platform webcam driver was identified in the audited hosted
tree; implement capture via the established FlashVM FFmpeg/camera boundaries,
with host platform adapters behind the DisVM service. Do not copy graphical
Inferno device code. Existing DisVM input routing remains the foundation for
keys, mouse and touch; native input translation and real-device tests remain.

## Build and configuration

Standalone C99 library, CMake 3.10. No VM, codec or renderer is linked by
`disvm_pcm`. `DVM_MEDIA_OSS` defaults to ON on Linux, otherwise OFF;
disable it if the OSS development headers are absent. `DVM_MEDIA_SDL2=ON`
uses the bundled SDL SDK or the existing SDL target in an embedding build.
Select this for Windows, Linux, macOS and Android audio. The provider does
not initialize an Android activity or automatically request OS permissions;
the embedding host must initialize SDL audio and manage its platform
lifecycle. `DVM_MEDIA_HOSTED=ON` adds `disvm_pcm_tree` using the existing
[installed hosted StyxRPC SDK](../../../lib/styxrpc/README.md).
The POSIX fd command is available on UNIX except Android; it does not
constitute a native Windows/macOS/Android DisVM runtime port. The currently
supported native DisVM runtime build is Linux64.

```sh
mkdir build-pcm && cd build-pcm
cmake ../disVM/native/media -DDVM_MEDIA_HOSTED=ON -DCMAKE_PREFIX_PATH=/path/to/sdk
cmake --build .
ctest --output-on-failure
```

To build SDL as well, add `-DDVM_MEDIA_SDL2=ON`; with the pinned SDL2
sources present, this builds them through the existing wrapper. No hardware
or driver is chosen implicitly. Use the [command reference](reference/device.md)
to attach to a delegated connected descriptor. No new listener or wire
protocol is created.

## File contract

Mount the tree at the path authorized by DisVM; there is no hardcoded guest
device directory. The two legacy names are `audio` and `audioctl`; supported playback providers also publish `audioqueue`.

| Node | Mode | Semantics |
| --- | --- | --- |
| audio | read, write, or both permissions | Each open selects **one** direction. OREAD captures, OWRITE submits playback, ORDWR is refused. Unavailable device: open fails, with no fallback. |
| audioqueue (optional) | ORDWR | [Controllable FIFO](PLAYBACK_QUEUE.md) with its own status and commands. |
| audioctl | read-only | Positional ASCII text: enc pcm, rate Hz, bits 16, chans 1/2, endian little, directions bitmask 1 capture / 2 playback. Directions are the delegated configuration, not proof hardware is present. |

An optional backwards-compatible observation uses a **one-byte positional
read at offset 128** on the granted `audioctl` fid: byte 0 means at least
one clunked deferred data request still retains its provider cookie; byte 1
means none. The canonical text, its stat length, ordinary sequential EOF,
and access modes are unchanged. Other reads beyond the text return EOF.
Older providers return EOF for this observation. It is not a hardware
status or grant and does not count active fids. The owner-side
[SDK observation](../../../lib/styxrpc/reference/server_io_retiring.md)
does not wait for retiring workers. FlashVM's paired microphone uses it
before its next open, with bounded polling; see
[paired capture](../../../flashVM/doc/STYX_RPC_PLAYER_MICROPHONE.md).
The [shared constants](../../../lib/styxrpc/include/styxrpc/pcm_control.h)
define the offset and values.

Signed interleaved S16LE, 8–192 kHz, one or two channels. Fixed format for
a publication, no resampling; open refuses a different effective format.
Byte offsets start at zero and must advance by the acknowledged byte count.
A fid preserves a fractional frame between arbitrary wire request lengths.
Close drops any incomplete output frame and queued audio; acknowledgment
means accepted bytes, not playback completion. Each backend call transfers
no more than 4096 bytes; SDL2 queues are limited to 32768 bytes per device
direction, capture overflow retires the stream rather than silently dropping
samples. A backend failure or cancellation after effects retires the stream.
After an uncertain write, close and reopen; never replay bytes. Open/close
are on the provider owner; deferred transfers use the existing StyxRPC
cancellation and per-fid serialization. Two fids may execute concurrently.
DisVM controls namespace grants. The provider's direction bits are the
host's explicitly delegated capability and do not replace DisVM policy.

This is a fixed-format, read-only subset of the Inferno audio control interface.
Full `audioctl` negotiation, status/revocation, PCM clock synchronization,
capture overrun recovery and drain, device enumeration/hotplug, FlashVM
mixer/capture binding, camera, input routing and cross-platform hardware
acceptance remain in R54; see [roadmap](../../../flashVM/doc/AIR_COMPATIBILITY_ROADMAP.md).

## Evidence

CMake 3.10.3, Linux x64, C99, warnings as errors: stream split/failure tests,
separate-process real StyxRPC request/cancel tests, and source-built Limbo
mounted reads/writes on both interpreter and JIT pass. The test driver
produces a deterministic byte sequence; no physical audio is claimed.
The existing wrapper fetched and verified pinned SDL2 2.32.10; the native SDL
dummy capture, playback and bounded-overflow test also passed (6 tests total, including the real StyxRPC FlashVM C-adapter test).
Windows, macOS, Android builds and all physical devices remain unverified.

- [DVI1 input through VFS](INPUT.md)

- [Linux evdev input provider](EVDEV.md) — explicit physical keyboard/relative pointer paths, no scanning.

- [Focused SDL2 input provider and tutorial](SDL_INPUT.md)
