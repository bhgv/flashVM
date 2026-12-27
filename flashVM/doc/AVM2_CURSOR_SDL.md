# SDL standard and animated color cursor presentation

[Русский](AVM2_CURSOR_SDL.ru.md) · [Common cursor API](AVM2_MOUSE_CURSOR.md)

The standalone SDL2 player declares persistent pointer support before
first-frame execution. The VM never owns an SDL cursor or window. Both AVM2 engines
write the same context request and the presentation loop reads it.

| VM request | SDL owner-thread action |
| --- | --- |
| ARROW | SDL_SYSTEM_CURSOR_ARROW |
| BUTTON, HAND | SDL_SYSTEM_CURSOR_HAND |
| IBEAM | SDL_SYSTEM_CURSOR_IBEAM |
| AUTO | Resolve against live Stage; unresolved AUTO restores the host baseline |
| CUSTOM | SDL_CreateRGBSurfaceFrom + SDL_CreateColorCursor from a copied RGBA8 frame |

CUSTOM uses the [context image registry](AVM2_CURSOR_IMAGE.md). A native
color creation probe must succeed before the adapter declares native
support; subsequent color creation failure clears only that capability.

Shape and visibility remain independent. The shape adapter owns up to
three standard cursor objects and one current color cursor per native
window (a replacement is briefly owned before freeing the previous one). It acquires a single
SDL-global shape lease only while its mouse focus is current and it is
not in the background. Transfer between player windows first releases the
previous lease. A later external cursor replacement is not overwritten
on release. The embedding host must keep its borrowed baseline cursor
alive until release. Closing a window frees only the shapes it owns.

The timer-only, dummy, offscreen and Android paths declare false for
persistent pointer support. A backend unable to create all three shapes
also declares false; this does not disable logical requests or general
pointer input. The color image is copied on the owner thread, using explicit endian
masks and the requested hotspot. Identical frames reuse the native shape.
A new snapshot, explicit binding or loss of the lease restarts at frame 0.
A zero frame rate holds frame 0. Positive frame rates use a bounded
monotonic SDL tick phase with wraparound and coalesce missed frames.
The window wait is capped at the next millisecond cursor deadline,
independently of movie FPS and host pause. No VM pointers are retained.
[Live AUTO selection](FVM_INPUT_RESOLVE_CURSOR.md) runs only for a focused
window with standard shapes, using the last published stage coordinates.
It does not change Mouse.cursor or dispatch events. A traversal failure
releases the shape lease and propagates the error. Physical devices,
non-X11 positive backends and host remapping after resize remain open.

## Reproduce the test

Build the existing desktop frontend with tests enabled, outside the
source tree. A Linux X11/Xvfb environment is required for the positive
shape check; Xvfb is only a test tool, not a player dependency.

```sh
cmake --build . --target flashvm_frontend_cursor_shape
SDL_VIDEODRIVER=x11 SDL_RENDER_DRIVER=software xvfb-run -a \
  ./frontend/flashvm_frontend_cursor_shape
```

The test checks actual standard and color SDL cursor objects, two copied
frames and their alpha, replacement after GC, tick wrap and wait deadline,
AUTO, focused-window application, leave events, ownership transfer,
external host replacement and the offscreen capability. Exit 77 means a video backend cannot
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
