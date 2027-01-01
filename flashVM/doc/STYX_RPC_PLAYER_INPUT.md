# DisVM-paired FlashVM input

[Русский](STYX_RPC_PLAYER_INPUT.ru.md) · [Paired player](STYX_RPC_PLAYER.md) · [Provider](../../disVM/native/media/INPUT.md)

## Launch

```sh
flashvm_styx_player --fd "$FD" --window --input devices/input devices/inputctl 2
```

FD is the already-connected DisVM session, not a local device. Both paths are relative to its delegated namespace, distinct, with an exact decimal contact count 0–16 (0 means no touch). The option also works with `--connect`, `--listen` and `--daemon` in DisVM mode, not FlashVM peer mode. The service must be mounted and authorized before launch. The player validates the exact ctl text and reads the optional retirement byte. It polls at 10 ms for up to 1000 ms, plus configured RPC deadlines, then attempts one data open. First EOF on the retirement query permits simpler providers without this observation.

## Select the input route

FlashVM handles keyboard, mouse and touch directly by default. For backward
compatibility the old explicit `--input DATA CTL CONTACTS` selects DisVM.
To grant DisVM paths but start with direct input:

```sh
flashvm_styx_player --fd "$FD" --window --input-route flashvm --input devices/input devices/inputctl 2
```

To start via DisVM, use `--input-route disvm` with the same grant.
During playback the DisVM controller writes one command to a fresh
`/flash/.state` fid at offset zero: `input disvm` or `input flashvm`.
For example, in Limbo:

```limbo
fd := sys->open("/flash/.state", Sys->OWRITE);
msg := array of byte "input disvm";
n := sys->write(fd, msg, len msg);
```

The status snapshot includes `input.route` (effective authority),
`input.requested` (requested authority), `input.state` (local, waiting,
ready, unavailable, retiring, switching), and `input.disvm` (0/1 grant).
A successful write acknowledges a request, not completion. Both routes
are gated during handover until the old worker retires and the VM owner
clears held state; a paused movie finishes handover after resume. Old
unmatched key/button releases must not produce events. Requests for DisVM
without a grant are rejected; failure of DisVM never implicitly selects
local input. Files, camera, microphone and sound routes are unaffected.
The three kinds still switch together. Independent routes remain open.

## Filter DisVM input

**0.3033.** Write `input disvm keyboard` or `input disvm mouse,touch` to a new control fid at offset zero. The [route controller](../src/styxrpc/player_input_route.c) accepts a nonempty subset of the launch filter. Plain `input disvm` restores the complete launch selection. `input flashvm` returns to local input. Both sources stay exclusive. Local devices are the default without a delegated input stream.

The state fields `input.disvm.grant`, `input.disvm.requested` and `input.disvm.kinds` show the launch ceiling, pending selection and applied DisVM filter. A refused command preserves the previous request. A changed filter retires the old stream even if authority stays with DisVM. Held pointers are cancelled before the replacement is admitted. On pause the owner waits for resume before calling the guest. The [paired test](../tests/styxrpc/paired_input_route.py) with `--refilter` checks the fence on a real provider, including a rejected attempt to add touch and a keyboard-only second stream.

To admit only keys and committed text from DisVM, set a filter at launch.

```sh
flashvm_styx_player --fd "$FD" --input devices/input devices/inputctl 2 --disvm-input-kinds keyboard
```

The [launch option](../src/styxrpc/player_main_cli.inc) can appear before or after `--input`. The [parser](../src/styxrpc/player_input.c) accepts a nonempty comma list of unique names with no whitespace. Unknown names, empty fields, repeated names or options and missing `--input` terminate launch with status 2. Omitting the filter admits all three kinds.

| Name | DVI1 records delivered to the movie |
| --- | --- |
| `keyboard` | Keys and committed text. When mouse is disabled, key records leave the pointer position unchanged. |
| `mouse` | Pointer, buttons and wheel. |
| `touch` | Contacts including mouse emulation according to the movie's mode. |

The filter applies on the DisVM route and survives handovers. In this example provider metadata must still declare two contacts. The movie sees zero maximum touch points. The [status snapshot](../src/styxrpc/player_input_route.c) lists permitted kinds in `input.disvm.kinds` in the order `keyboard,mouse,touch`. The field is empty without a grant. The direct FlashVM route retains normal local input.

The filter controls [movie delivery](../src/styxrpc/player_input_delivery.c). The terminal still sends its original stream to the provider. The reader validates all records. Skipped records count toward the eight per turn. RESET always releases held state. The [AVM2 process test](../tests/styxrpc/paired_avm2_input.py) covers all seven subsets, event order and DisVM status. The [AVM1 test](../tests/styxrpc/player-input-wire.cpp) covers reset and pointer position.

## In a SWF

For example, attach a standard AS2 Key and Mouse listener, unchanged from a standalone SWF:

```actionscript
var listener = {};
listener.onKeyDown = function() { trace(Key.getCode()); };
listener.onMouseDown = function() { trace("down: " + _root._xmouse); };
listener.onMouseWheel = function(delta) { trace(delta); };
Key.addListener(listener);
Mouse.addListener(listener);
```

For the deterministic test provider the first key is 65 (A), the first primary down is at x=102, and the wheel delta is −1.5 lines. The key snapshot and pointer position are already published before callbacks. Regular ClipActions, focus text and stage hit tests use the prior VM routes. The touch capability is published only on successful admission (maximum 16). In touch-point mode the adapter uses native TouchEvent; otherwise a primary contact is translated to mouse down/move/up. No gesture recognition, composition/IME preedit or horizontal wheel axis in DVI1. Committed text and non-ASCII input use UTF-8 TEXT records, not invented virtual key codes.

### AS3 / AVM2 example

Use SWF 11 (Player 10.2 profile) or later for this example. In the document
class, use ordinary typed listeners; the device route is not visible to the
script.

```actionscript
import flash.events.TouchEvent;
import flash.ui.Multitouch;

Multitouch.inputMode = "touchPoint";
stage.addEventListener("touchBegin", point);
stage.addEventListener("touchEnd", point);
stage.addEventListener("cancel", cancelled);

function point(event:TouchEvent):void {
    trace(event.touchPointID);
}

function cancelled(event:*):void {
    // Drop application-held contact IDs and cancel any pointer drag.
}
```

The [complete test document](../tests/styxrpc/PairedInputMovie.as) uses
keyboard modifiers, a focused editable TextField, cancelable TextEvent,
middle/primary mouse buttons and two independent touch IDs. The source
compiler accepts TouchEvent, Multitouch and MultitouchInputMode as imported
reference classes. Runtime API availability still follows the movie profile.
Changing the mode during a contact does not change that contact's route.
Unknown pressure appears as NaN. On RESET the Stage receives the existing
FlashVM host `cancel` event once if a primary/middle press or raw contact
was active; clear your application's own held state on that event. This
is a Stage-level host cancellation, not fabricated touchEnd/mouseUp/click.

## Owner and lifecycle

A reader thread validates complete records then transfers to a FIFO of 64 records plus one producer record. Full FIFO waits, does not drop transitions. The owner performs no RPC and dispatches at most eight records per poll, with up to two polls per loop; idle polling with a reader is capped at 10 ms. Every callback is fenced by scene generation. Stop/pause or replacement cancels the exact worker and discards undelivered old input. On withdrawal/reset, held keys, queued input, drag, primary/middle presses and tracked contacts are cleared without synthesizing mouseUp/click/touchEnd; on pause this occurs on the resumed owner turn. Terminal failure remains sticky for the movie generation. No local SDL guest key/mouse/touch/text fallback while the DisVM route is selected, even if refused or disconnected. Window resize and close remain host lifecycle operations.

Direct terminal input is now the supported default route; the existing IDE hostInput mechanism is not a substitute for the DisVM route.

## Check

Use the [source-authored AVM1 paired test](../tests/styxrpc/player-input-wire.cpp) and the [mounted DisVM example](../../disVM/native/media/tests/mounted_input.b). [Linux evdev provider](../../disVM/native/media/EVDEV.md) can publish keyboard and relative pointer to a DisVM mount; pass its authorized paths and contact count 0. [End-to-end AVM1 test](../tests/styxrpc/player-evdev-wire.cpp) uses native-record pipes, not physical hardware. Physical-device acceptance, other platforms, IME/gesture acceptance and remaining AVM2 integration cases and migration of legacy terminal mode remain open.

[The embeddable SDL2 provider](../../disVM/native/media/SDL_INPUT.md) publishes a selected window through the same files; the example uses dummy SDL and a separate server. Not automatically wired into the old terminal/IDE.

In mouse emulation mode, a contact that did not acquire the primary mouse lane at begin is never promoted later; physical release does not end a touch-owned press and vice versa. Raw TOUCH_POINT mode remains independent.

[Terminal window as a DisVM provider](STYX_RPC_TERMINAL_INPUT.md) — explicit `--terminal-input-fd` mode with two connections.

### Real AVM2 process test

The headless test requires Linux, fonts, StyxRPC, Python 3/fontTools and the
native DisVM runtime plus Limbo compiler. Configure the runtime with the
source-matched [native launch SDK](../../disVM/runtime/TERMINAL-LAUNCH-CLI.md#build--сборка)
(`DVM_TERMINAL_LAUNCH_SDK`); the minimal runtime cannot mount paired sessions.
On early failure the supervisors print the remaining peer diagnostics alongside
the readiness failure. From the repository root, for a configured FlashVM build
directory:

```sh
cd build/flashvm
cmake . -DFVM_DVM_INPUT_RUNTIME=/path/to/disvm \
  -DFVM_DVM_INPUT_LIMBO=/path/to/limbo
cmake --build . --target flashvm_paired_avm2_input_provider
cmake --build . --target flashvm_styx_player
ctest --output-on-failure -R flashvm_paired_avm2_input
```

The build-host native AS3 compiler is built automatically, or select an
existing one using `FVM_NATIVE_AS3_COMPILER`. The [Python supervisor](../tests/styxrpc/paired_avm2_input.py)
generates an original test font under the DisVM namespace at
`/fonts/default.ttf`, compiles the AVM2 SWF and [Limbo controller](../tests/styxrpc/paired-avm2-input.b)
into a temporary directory, then connects an [independent terminal](../tests/styxrpc/paired-avm2-input-provider.c)
to DisVM. Only after the SWF announces readiness does it release the provider.
The exact ordered trace verifies inserts/vetoes, duplicate/orphan contact
suppression, sensor units, mid-contact mode changes, reset and real click
after reset. The controller reads the actual player execution counters
while the terminal is idle; the provider verifies its sole capture closes.
Neither a physical touchscreen nor a host-window SDL path is tested here.
The JIT case is registered only when JIT is enabled.

### Test route switching

The [supervisor](../tests/styxrpc/paired_input_route.py) compiles
[SWF 11](../tests/styxrpc/InputRouteMovie.as) and a
[Limbo controller](../tests/styxrpc/paired-input-route.b), connects an
[independent provider](../tests/styxrpc/paired-input-route-provider.c)
with two non-overlapping captures and checks the exact trace order.
This covers held keys/buttons, pause, revoked releases and status queries.
The window variant uses a [test-only SDL probe](../tests/styxrpc/player-input-route-probe.c)
to add native keys, middle button and touch (mouse emulation); SDL input
does not reach the guest during DisVM authority, and new input is delivered
once direct authority resumes, without prior orphan releases. It uses SDL
dummy, not physical devices. No test wrapper is built into the stock player.

```sh
cmake --build . --target flashvm_paired_input_route_provider
cmake --build . --target flashvm_styx_player
ctest --output-on-failure -R paired_input_route
# With FVM_BUILD_DESKTOP_FRONTEND=ON:
cmake --build . --target flashvm_window_route_probe
ctest --output-on-failure -R window_input_route
```
