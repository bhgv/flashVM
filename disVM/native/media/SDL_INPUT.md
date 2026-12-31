# Focused SDL2 input provider for DisVM

[Русский](SDL_INPUT.ru.md) · [DVI1 input](INPUT.md) · [API](REFERENCE.md#focused-sdl2-input) · [Paired FlashVM player](../../../flashVM/doc/STYX_RPC_PLAYER_INPUT.md)

## Why this adapter exists

A presentation terminal may already own an SDL2 window. In the paired mode, the guest must not also read SDL events directly. The terminal publishes normalized input through the DisVM-owned namespace and FlashVM consumes the explicitly granted ordinary files.

```text
Selected SDL window (host event thread)
  -> dvm_sdl_input_feed (normalize, copy)
  -> bounded DVI1 FIFO (no VM pointers)
  -> DisVM input / inputctl (StyxRPC server thread)
  -> FlashVM input worker -> movie owner -> AVM callbacks
```

This is an embeddable C99 provider, not a second window, a global hook, a new UI toolkit or an automatic replacement of the legacy player terminal. It never calls SDL_PollEvent, starts text input, grabs keyboard/mouse or opens a device. The owner selects the window, supplies focus and actual stage viewport, and mounts/delegates the publication. SDL2 sources are obtained through the existing bundled dependency. The portable mapping uses SDL2 on Windows, Linux, macOS and Android in principle; the hosted Styx build and dummy-window tests here were verified on Linux only.

## Build and run the test

From the repository root, against the installed hosted StyxRPC SDK:

```sh
mkdir -p build-media
cd build-media
cmake ../disVM/native/media -DCMAKE_PREFIX_PATH="$SDK" \
  -DDVM_MEDIA_HOSTED=ON -DDVM_MEDIA_SDL2=ON \
  -DDVM_MEDIA_OSS=OFF -DDVM_MEDIA_V4L2=OFF -DDVM_MEDIA_EVDEV=OFF
cmake --build . --target disvm-input-sdl-test
ctest --output-on-failure -R 'disvm-input-sdl'
```

Use the existing project SDL2 configuration and CMake 3.10. The library target is `disvm_input_sdl`. The [complete C example](tests/input_sdl.c) has a real SDL dummy window, a connected FD, a server thread and a client; [source-authored events](tests/input_sdl_fixture.c) provide an independent wire oracle. The optional mounted Limbo test [mounted_sdl_input.b](tests/mounted_sdl_input.b) uses repeated short reads; set the DisVM and Limbo test paths as described in [media setup](README.md). No physical device is required. To run the FlashVM client test with the same provider, configure the FlashVM headless Styx test build with `-DFVM_DVM_SDL_INPUT_FIXTURE=/absolute/path/build-media/disvm-input-sdl-test`, build `flashvm_tests_paired_sdl_wire` and run the corresponding CTest.

## Embed in a terminal

In the host thread, after creation of your existing window:

```c
#include "input_sdl.h"

/* Existing SDL_Window *window; stage has 320 x 160 logical pixels. */
DvmSdlInput *source = dvm_sdl_input_create(SDL_GetWindowID(window),
    320, 160, 2, !!(SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS));
if (!source) return 1;
DvmInputTree *tree = dvm_sdl_input_tree_create(source);
if (!tree) { dvm_sdl_input_destroy(source); return 1; }
/* Serve tree on a connected transport in the server thread;
   mount it in DisVM and delegate input/inputctl with contacts=2. */
```

When handling each event in the existing host event loop, pass a fresh view calculated from the actual presentation geometry (window units, NOT HiDPI drawable pixels):

```c
/* Example: 200 x 100 window, viewport at (20, 10), 160 x 80. */
DvmSdlInputView view = {200, 100, 20, 10, 160, 80};
int queued = dvm_sdl_input_feed(source, &event, &view);
if (queued < 0) {
    /* Current stream failed/retired: stop delegating this fid. */
}
```

A point at window (10,5) becomes stage (-20,-10), including the letterbox. The guest receives signed Q24.8 coordinates; do not clamp or transform a second time. Touch positions are normalized against the full native window before viewport mapping. Supply NULL view only for events that need no coordinates. For publication before a window exists, use [create_unbound](reference/dvm_sdl_input_create_unbound.md) then [bind](reference/dvm_sdl_input_bind.md); window/extent changes reset queued events and holds without remounting. [feed_transformed](reference/dvm_sdl_input_feed_transformed.md) accepts an explicit affine mapping instead of the viewport. Pass lifecycle events too, not only keys/buttons. The source does not collect held keys from before admission or synthesize new presses when focus returns.

Teardown: call [retire](reference/dvm_sdl_input_retire.md), close/shutdown the connection, join the server and stop the host's calls, destroy the tree, then destroy the source. The transport is consumed by [tree serve](reference/dvm_input_tree_serve.md); the tree borrows the source for its entire life.

## Supported events and failure conditions

| Input | Behavior |
|---|---|
| Keyboard | Per-scancode holds, aggregate Flash virtual codes, observed repeats, Caps/Num flags; approximate ASCII from existing SDL mapping. |
| Text | Confirmed SDL_TEXTINPUT UTF-8 only; no preedit, clipboard or invented key codes. |
| Mouse | Signed stage coordinates, balanced primary and middle transitions, right click on observed release; precise vertical wheel with fractional remainder and FLIPPED direction. |
| Touch | 0–16 configured simultaneous contacts; stable bounded slot per full 64-bit device/finger pair, pressure when known, unknown size zero, no primary promotion; SDL-generated touch/mouse duplicates suppressed. |
| Focus | Selected-window focus loss/hide/minimize and app background produce a RESET, clear holds and suspend input until focus gain; selected window CLOSE permanently retires the source. |

No horizontal wheel, gestures, IME composition, gamepad or device discovery. The configured touch capacity is a declaration, not automatic hardware detection. One live data fid, 128 full records, idle cancellation checked every 10 ms. Overflow, invalid UTF-8 or unrepresentable coordinate terminates the current stream and discards queued records; the guest must reset, not silently lose releases. A new data open after close starts from empty mapper state, unless the source was permanently retired. A source may be admitted while unfocused; no events are collected until focus gain.

Remaining: connect this provider to the actual paired player/IDE event loop and namespace delegation, preserve ownership over window replacement, add real-device acceptance on Windows/Linux/macOS/Android, and improve AVM2 touch/IME/gesture coverage. The legacy direct terminal is not silently converted or used as fallback for an explicit DVI1 grant.

[Header](input_sdl.h) · [Implementation](input_sdl.c) · [Mapping](input_sdl_map.c) · [Keyboard](input_sdl_keys.c)

[Connect the windowed paired FlashVM](../../../flashVM/doc/STYX_RPC_TERMINAL_INPUT.md): a separate FD and DisVM mount. Legacy IDE hostInput is not migrated.
