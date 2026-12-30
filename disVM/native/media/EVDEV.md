# Linux evdev keyboard and relative pointer

[Русский](EVDEV.ru.md) · [DVI1 service](INPUT.md) · [Player](../../../flashVM/doc/STYX_RPC_PLAYER_INPUT.md) · [API](REFERENCE.md)

## Purpose

DisVM owns the input resource. This provider translates Linux kernel input
records from explicitly selected devices into the existing DVI1 files.
FlashVM consumes those files through the delegated Styx/VFS session; it does not
open the Linux input devices itself, or fall back to SDL if the grant fails.

| Layer | Responsibility |
|---|---|
| Linux evdev | Produce native records from the selected devices |
| `disvm-input-device` | Check the device on data open, normalize, serve input/inputctl |
| DisVM | Mount the service and delegate access to the exact paths |
| FlashVM | Validate records, dispatch them on the movie owner |

This is a low-level terminal adapter, not desktop input focus management.
Use it for deliberately selected devices (for example a dedicated Linux
framebuffer terminal). It neither grabs devices nor enumerates them.
The selector must choose devices and arrange permissions outside FlashVM.
No global keyboard collection or implicit device discovery is performed.

## Build and connect

Build the hosted media project with the existing installed StyxRPC SDK:

```sh
mkdir -p build-media
cd build-media
cmake ../disVM/native/media \
  -DDVM_MEDIA_HOSTED=ON -DDVM_MEDIA_EVDEV=ON \
  -DStyxRpc_DIR=/path/to/sdk/lib/cmake/StyxRpc
cmake --build . --target disvm-input-device
```

Linux headers must include `linux/input.h`. CMake 3.10, C99.

The DisVM service launcher supplies an already-connected, owned descriptor
(3 or higher) and chosen device paths. For example, with two deliberately
assigned keyboard and mouse devices, a stage of 800×600 pixels:

```sh
disvm-input-device "$SERVER_FD" 800 600 /dev/input/event4 /dev/input/event5
```

The device numbers above are illustrative, not defaults. Mount the corresponding
connection in DisVM, e.g. under `/devices`. File opens must be explicitly granted
by the DisVM namespace. Pass the player's own connected session, not the
provider's FD:

```sh
flashvm_styx_player --fd "$PLAYER_FD" --window --input devices/input devices/inputctl 0
```

The final zero declares that this adapter has no touch contacts.
The descriptor handoff/mount pattern is exercised by [mounted.py](tests/mounted.py).
See [command reference](reference/disvm-input-device.md) for all arguments.

## Normalization and failure

* At each data open, all paths must be readable real evdev character devices
  with at least one supported key/button or relative axis; duplicate physical
  devices and partial admission are rejected. The metadata describes the
  configured format, not a proof of device accessibility.
* The pointer starts at the centre of a fixed stage extent. One relative count
  is one stage pixel; both axes accumulate until SYN_REPORT or a subsequent
  key/other relative event. Clamp to [0,width−1] and [0,height−1] pixels.
  No acceleration, desktop cursor synchronization or dynamic resize.
* Key and primary/middle button holds are aggregated across up to four devices.
  Ignore orphan releases and duplicate presses; repeat emits key-down for an
  observed held key. Secondary click is emitted on balanced release.
  Initial state is neutral: no recovery of pre-existing holds or OS LED state.
* US ASCII for Key polling uses stream-local Shift/Caps/Num state. Ctrl/Alt
  suppress ASCII. This is not a system keyboard layout or committed text;
  IME, international text and composition need a separate source of TEXT.
* Vertical wheel preserves signed 1/256-line units, using high-resolution
  wheel capability when reported by the kernel (120 counts per line);
  ignore its duplicate legacy wheel. When multiple devices have events ready,
  select round-robin, not by global timestamps.
* On overrun (SYN_DROPPED), EOF, short record, invalid mapped transition,
  unrepresentable wheel value or device loss, retire the aggregate stream.
  No later records from a lost-sync capture, no silent native fallback.
  Idle poll checks cancellation at 10 ms; normal OS scheduling/RPC delays
  still apply. New explicit open creates a fresh capture.

## Verify

The [native pipe fixture](tests/input_evdev_fixture.c) feeds authored evdev
records through the **production** poll/read/mapper. It exercises fragmented
real Styx VFS reads and loss of sync. The [mounted Limbo example](tests/mounted_evdev.b)
verifies record order, signed wheel and error in real DisVM interpreter/JIT.
[Missing-device test](tests/mounted_evdev_refusal.b) checks refusal despite
available metadata. [Paired FlashVM test](../../../flashVM/tests/styxrpc/player-evdev-wire.cpp)
checks AVM1 callbacks and state withdrawal from a connected VFS session.
The tests do not require or capture a physical keyboard/mouse.

Physical Linux acceptance remains to be run with purposely selected real
devices. Absolute pointers, touch, horizontal wheel, layout/IME, per-window
focus, device hotplug/recovery, Windows/macOS/Android native providers and
the older paired terminal route are not completed here.
