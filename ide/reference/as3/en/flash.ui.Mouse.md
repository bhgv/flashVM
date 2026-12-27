# flash.ui.Mouse

The SDL2 player applies standard and animated color shapes on its owner thread; dummy/offscreen do not declare a persistent pointer. [SDL](../../../../flashVM/doc/AVM2_CURSOR_SDL.md).

[Русский](../ru/flash.ui.Mouse.md)

Static interface for context-owned cursor requests. `hide()` and `show()`
change visibility. From FP10.0, `cursor` selects a [standard shape](flash.ui.MouseCursor.md);
an invalid string is rejected. From 10.1, `supportsCursor` reports a host
declaration. From 10.2, `supportsNativeCursor` reads an independent host declaration,
and `cursor` accepts [custom names registered by the host](../../../../flashVM/doc/AVM2_CURSOR_IMAGE.md).
The SDL presenter declares native support only after a real color cursor probe.

FP10.2 admits `registerCursor` and `unregisterCursor` using
[MouseCursorData](flash.ui.MouseCursorData.md) and the shared snapshot API.

[Contract](../../../../flashVM/doc/AVM2_MOUSE_CURSOR.md) · [Example](../../../../flashVM/examples/actionscript/swf10_mouse_cursor/README.md)
