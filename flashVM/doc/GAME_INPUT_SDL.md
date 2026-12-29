# SDL2 GameInput host (0.2790)

[Русская версия](GAME_INPUT_SDL.ru.md) · [Host C ABI](GAME_INPUT_HOST.md) ·
[ActionScript GameInput](AVM2_GAME_INPUT.md) · [Player](../frontend/README.md)

## Architecture and usage

The standalone visible SDL2 player owns one optional joystick provider per
playback context. It opens the joystick subsystem before scene import, so the
first constructor can read `GameInput.isSupported` and enumerate devices.
Support means SDL initialized successfully, not that any joystick exists.
An unavailable subsystem leaves the guest unsupported and does not prevent
movie playback. Offscreen capture and managed/embedded playback sessions do
not automatically acquire controllers. A custom embedding host can use the
portable C ABI instead.

Connect an SDL-recognized controller before launching the player, or connect
it during playback. Build the ordinary SDL2 player as described in the
[frontend guide](../frontend/README.md); no new external dependency or
command-line switch is needed. The guest uses `GameInput.getDeviceAt`,
enables the device and reads its controls as in the
[AS3 example](AVM2_GAME_INPUT.md#typical-as3-use). Enumerate the actual
control IDs rather than assuming a particular physical button order.

| Raw SDL layout | FlashVM control IDs | Value range |
| --- | --- | --- |
| Analog axes in SDL index order | AXIS_0, AXIS_1, … | [-1, 1]; -32768 and +32767 map to exact endpoints |
| Digital buttons in SDL index order | BUTTON_0, BUTTON_1, … | 0 or 1 |
| Hats in SDL index order, X then Y | HAT_0_X, HAT_0_Y, … | -1, 0, 1; right and down are positive |

An SDL instance ID supplies the device ID (`SDL_JOYSTICK_<instance>`).
This identifies a connection, not a persistent hardware serial number.
The VM gives it a new token at reconnection. Names that do not fit the
existing valid UTF-8 127-byte limit use the fallback label "SDL joystick".
A whole joystick with more than 64 represented controls, or no supported
controls, is skipped, not partially exposed. At most 16 simultaneous
connections are registered; free slots become eligible on a later poll.
Relative trackballs, mapped semantic GameController names, rumble, sensor
streams, driver-contention usability and platform-specific layouts are
not provided by this adapter.

## Owner scheduling and cleanup

The owner reconciles disconnected instances first, then discovers openable
ones, and reads all controls of each enabled device into a complete sample.
It offers the sample to the existing native scheduler before connection
callbacks and before a real timeline tick. The usual maximum idle wait is
10 ms, shortened to an enabled positive sampleInterval if smaller (minimum
1 ms). This is a scheduling bound, not a realtime or catch-up guarantee.
No samples are offered by the backgrounded playback loop. A zero interval
still commits the latest offer at an actual frame. Event delivery and cache
retention continue to follow the existing guest rules.

The private adapter acquires one SDL joystick subsystem reference and
releases exactly its own reference after closing all acquired joystick
handles and retiring their tokens. It does not drain SDL events or change
global SDL event settings. No guest objects are retained. The borrowed
context must outlive the provider; use the same owner thread throughout.
The provider is exclusive to its context and refuses a context with an
already active provider.

[Private declarations](../src/multimedia/input/sdl_game_input.h) ·
[Implementation](../src/multimedia/input/sdl_game_input.c) ·
[Player setup](../frontend/common/player_impl/playback_setup.inc) ·
[Owner loop](../frontend/common/player_impl/playback_loop.inc) ·
[Cleanup](../frontend/common/player_impl/playback_cleanup.inc).

## Reproducible check

With the optional desktop frontend and regression tests enabled, run:

```sh
ctest --output-on-failure -R flashvm_frontend_sdl_game_input
```

[Source-built test](../frontend/tests/sdl_game_input.cpp) uses actual SDL
virtual joysticks (available since SDL 2.0.14); the provider itself uses the
existing 2.0.9 API baseline. The first virtual device verifies axes, buttons,
hats, disabled input, frame sampling and a positive interval. A second
device exercises exactly 64 controls and an oversized device is skipped.
Detach removes the first VM token without disturbing the second; reopening
preserves the separate host SDL subsystem reference and allocates a fresh
token. The test also checks that a reserved SDL user event remains queued.

Linux x86-64: the source-built C90 adapter and C++98 virtual test were
checked with the pinned SDL 2.32.10 headers and the installed 2.32.4 runtime.
The actual player coordinator was compiled with the adapter enabled.
The test does not constitute a physical device, visible-window, packaged
Windows/macOS/Android, or historical Flash Player acceptance result.


## End-to-end guest check (0.2791)

The adapter refreshes SDL outside the joystick lock (the update can deliver SDL
events), then holds SDL's joystick lock over discovery, retirement and coherent
read/offer. The owner releases it on every exit, including a rejected VM
publication. No guest code executes under this lock. A negative test offers stale time, then a different SDL thread acquires
and releases the lock, exercising the failed-publication exit. The VM's own owner-thread
contract is unchanged; this also serializes joystick enumeration and sampling
against a different SDL host thread.

The optional `flashvm_frontend_sdl_avm2_game_input` test uses the same original
ABC fixture as [the headless matrix](../tests/avm2_game_input.cpp). After the
48 core combinations, the [SDL guest cases](../tests/avm2_game_input_sdl_test.inc)
run SWF21 and SWF24, each in interpreter and JIT, with traced strings. They
attach virtual SDL joysticks, enable via actual ABC, observe typed device
events, coalesced CHANGE, frame and positive interval samples, and decode the
cached rows and NaNs from the guest ByteArray. They also verify GC, stale
identity, detach and reconnect. The virtual SDL test checks actual JIT entries
without fallback when native JIT is available.

```sh
ctest --output-on-failure -R flashvm_frontend_sdl_.*game_input
```

Linux x86-64 manual source build: 48 headless combinations and four additional
SDL/ABC combinations passed with the same pinned header/system-runtime pairing.
The controller is virtual, not physical; no packaged or other-platform
acceptance is claimed.
