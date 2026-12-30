# Keyboard, pointer and touch in the DisVM namespace

[Русский](INPUT.ru.md) · [Media services](README.md) · [Player setup](../../../flashVM/doc/STYX_RPC_PLAYER_INPUT.md) · [DVI1 SDK](../../../lib/styxrpc/INPUT_STREAM.md)

## Architecture

A terminal input source normalizes its events to DVI1 and the DisVM service publishes two ordinary VFS files in an authorized mount. Neither a native event struct nor a pointer crosses the connection. The source can be on the presentation terminal or another host. DisVM decides the namespace and access rights; FlashVM reads only the granted files. The portable tree does not enumerate, select or implicitly open physical devices.

| File | Mode | Content |
| --- | --- | --- |
| `input` | 0444 | Ordered fixed 64-byte records. Sequential offset starts at 0. |
| `inputctl` | 0444 | Exact ASCII `enc dvi1\ncontacts N\n`, where N is the maximum concurrent touch points (0–16). |

See the [wire layout](../../../lib/styxrpc/INPUT_STREAM.md). One active data fid per tree, one server owner per tree; a second data open is refused until close actually completes. Driver open starts a fresh event stream; no stale input from closed fids. One record is retained across short reads (the provider never crosses a record boundary). Writes and nonsequential data offsets are rejected. A terminal failure or uncertain cancelled event poisons the data fid; never replay a read to recover it. The optional one-byte read at ctl offset 128 returns 0 while a clunked deferred request retains a cookie, 1 otherwise. Ordinary reads beyond canonical metadata return EOF. This uses the existing [deferred I/O](../../../lib/styxrpc/DEFERRED_IO.md), not a new Styx operation.

## Implement a provider

Build the hosted media library against the installed StyxRPC C SDK (CMake 3.10):

```sh
mkdir -p build-media
cd build-media
cmake ../disVM/native/media -DCMAKE_PREFIX_PATH="$SDK" -DDVM_MEDIA_HOSTED=ON
cmake --build .
ctest --output-on-failure -R input
```

1. Implement the `DvmInputDriver` table in [input_tree.h](input_tree.h). The open callback receives borrowed configuration and returns one owned handle on success. Never open devices before admission. The recv callback fills exactly one initialized event, returning 1, or 0 on cancellation, disconnect, loss of synchronization or failure. Poll its supplied cancellation callback during device waits; no blocking indefinitely. The close callback releases the handle exactly once after deferred I/O has stopped.
2. Create and serve the tree using the [reference](REFERENCE.md). The connected transport is consumed by serve; the server borrows the tree. Destroy the server before the tree.
3. Mount the service using the existing DisVM namespace mechanism and explicitly delegate the two paths. The test service in [input_fixture.c](tests/input_fixture.c) illustrates the entire lifecycle, including a delayed cancellation and a fresh sequence on reopen.
4. The runnable [mounted Limbo example](tests/mounted_input.b) reads one complete DVI1 event using repeated 11-byte reads. Check its output `PASS mounted DVI1 input` using the test runner with the matching Limbo compiler and DisVM interpreter/JIT. It does not open real hardware.

The provider must normalize coordinates to stage pixels before publication. For a real touch device, keep stable IDs and mark at most one contact as primary. Do not send duplicate synthesized mouse transitions for that contact, and do not overlap an emulated primary touch press with a physical primary mouse press. Text is committed UTF-8 only; composition, keyboard layout, focus arbitration and gesture recognition remain source/adapter work. An OS queue overrun requires retirement or a deliberate RESET; DVI1 must not silently lose transitions.

## Availability and limits

The tree and wire codec are portable C. The tested host service uses the existing pthread/POSIX Styx transport. [Linux evdev](EVDEV.md) now provides an opt-in relative mouse/key adapter with explicit device paths. [SDL2](SDL_INPUT.md) adds an embeddable focused window source with absolute pointer, committed text and touch; legacy terminal integration, physical-device acceptance on all platforms, IME composition and gestures remain open. Device access and delivery authority remain with DisVM. [Player owner tests](../../../flashVM/tests/styxrpc/player-input-wire.cpp) use deterministic events, not hardware acceptance tests.
