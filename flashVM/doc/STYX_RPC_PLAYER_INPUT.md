# DisVM-paired FlashVM input

[Русский](STYX_RPC_PLAYER_INPUT.ru.md) · [Paired player](STYX_RPC_PLAYER.md) · [Provider](../../disVM/native/media/INPUT.md)

## Launch

```sh
flashvm_styx_player --fd "$FD" --window --input devices/input devices/inputctl 2
```

FD is the already-connected DisVM session, not a local device. Both paths are relative to its delegated namespace, distinct, with an exact decimal contact count 0–16 (0 means no touch). The option also works with `--connect`, `--listen` and `--daemon` in DisVM mode, not FlashVM peer mode. The service must be mounted and authorized before launch. The player validates the exact ctl text and reads the optional retirement byte. It polls at 10 ms for up to 1000 ms, plus configured RPC deadlines, then attempts one data open. First EOF on the retirement query permits simpler providers without this observation.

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

## Owner and lifecycle

A reader thread validates complete records then transfers to a FIFO of 64 records plus one producer record. Full FIFO waits, does not drop transitions. The owner performs no RPC and dispatches at most eight records per poll, with up to two polls per loop; idle polling with a reader is capped at 10 ms. Every callback is fenced by scene generation. Stop/pause or replacement cancels the exact worker and discards undelivered old input. On withdrawal/reset, held keys, queued input and drag/primary press are cleared without synthesizing mouseUp/click; on pause this occurs on the resumed owner turn. Terminal failure remains sticky for the movie generation. No local SDL guest key/mouse/touch/text fallback with an explicit input grant, even if refused or disconnected. Window resize and close remain host lifecycle operations.

The older paired terminal event path without `--input` remains for IDE compatibility during migration; it is not acceptance of the requirement that all paired guest input enter DisVM VFS. Standalone input is unchanged.

## Check

Use the [source-authored AVM1 paired test](../tests/styxrpc/player-input-wire.cpp) and the [mounted DisVM example](../../disVM/native/media/tests/mounted_input.b). [Linux evdev provider](../../disVM/native/media/EVDEV.md) can publish keyboard and relative pointer to a DisVM mount; pass its authorized paths and contact count 0. [End-to-end AVM1 test](../tests/styxrpc/player-evdev-wire.cpp) uses native-record pipes, not physical hardware. Physical-device acceptance, other platforms, complete AVM2 touch/IME/gesture acceptance and migration of legacy terminal mode remain open.

[The embeddable SDL2 provider](../../disVM/native/media/SDL_INPUT.md) publishes a selected window through the same files; the example uses dummy SDL and a separate server. Not automatically wired into the old terminal/IDE.

In mouse emulation mode, a contact that did not acquire the primary mouse lane at begin is never promoted later; physical release does not end a touch-owned press and vice versa. Raw TOUCH_POINT mode remains independent.

[Terminal window as a DisVM provider](STYX_RPC_TERMINAL_INPUT.md) — explicit `--terminal-input-fd` mode with two connections.
