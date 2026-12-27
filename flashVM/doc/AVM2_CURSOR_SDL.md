# SDL standard cursor presentation

[Русский](AVM2_CURSOR_SDL.ru.md) · [Common cursor API](AVM2_MOUSE_CURSOR.md)

The standalone SDL2 player declares persistent pointer support before
first-frame execution. The VM never owns an SDL cursor or window. Both AVM2 engines
write the same context request and the presentation loop reads it.

| VM request | SDL owner-thread action |
| --- | --- |
| ARROW | SDL_SYSTEM_CURSOR_ARROW |
| BUTTON, HAND | SDL_SYSTEM_CURSOR_HAND |
| IBEAM | SDL_SYSTEM_CURSOR_IBEAM |
| AUTO, CUSTOM | Release our standard shape and restore the host's previous cursor |

CUSTOM is a [logical image request](AVM2_CURSOR_IMAGE.md); this adapter
currently declares false for native custom images.

Shape and visibility remain independent. The shape adapter owns up to
three SDL cursor objects per native window. It acquires a single
SDL-global shape lease only while its mouse focus is current and it is
not in the background. Transfer between player windows first releases the
previous lease. A later external cursor replacement is not overwritten
on release. The embedding host must keep its borrowed baseline cursor
alive until release. Closing a window frees only the shapes it owns.

The timer-only, dummy, offscreen and Android paths declare false for
persistent pointer support. A backend unable to create all three shapes
also declares false; this does not disable logical requests or general
pointer input. Physical-device testing, custom MouseCursorData,
animated cursors and AUTO selection by display-list target remain open.

## Reproduce the test

Build the existing desktop frontend with tests enabled, outside the
source tree. A Linux X11/Xvfb environment is required for the positive
shape check; Xvfb is only a test tool, not a player dependency.

```sh
cmake --build . --target flashvm_frontend_cursor_shape
SDL_VIDEODRIVER=x11 SDL_RENDER_DRIVER=software xvfb-run -a \
  ./frontend/flashvm_frontend_cursor_shape
```

The test checks the actual SDL cursor object, AUTO, focused-window
application, leave events, ownership transfer, external host replacement
and the offscreen capability. Exit 77 means a video backend cannot
provide system shapes; it is not evidence of physical cursor support.
The existing legacy visibility and SDL subsystem ownership regressions
remain separate.

End-to-end source AS3 player test (point at the FlashVM checkout and pinned ASC/Ruffle):

```sh
ROOT=/path/to/flashVM
cmake --build . --target flashvm_player
xvfb-run -a python3 "$ROOT/flashVM/frontend/tests/cursor_host_movie.py" \
  --ruffle /path/to/ruffle --player "$PWD/frontend/flashvm_player" \
  --source "$ROOT/flashVM/examples/actionscript/swf10_mouse_cursor/CursorHostMovie.as"
```

Implementation: [SDL lease](../frontend/common/sdl_cursor_shape.inc),
[window adapter](../frontend/common/sdl_window.c),
[C90 regression](../frontend/tests/cursor_shape.c).
