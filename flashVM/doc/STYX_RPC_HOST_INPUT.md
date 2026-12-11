# Window input for paired movies

[Русский](STYX_RPC_HOST_INPUT.ru.md) · [Paired player](STYX_RPC_PLAYER.md) · [IDE](../../ide/DESKTOP-PAIRED.md)

A movie uploaded to the paired player with `--window` receives the
`hostInput` object. Use it when a remote application owns the editor or
the other input policy. FlashVM samples SDL2 on its window thread. ActionScript
decides which messages to send over the application's existing connection.

| Operation | Behavior |
| --- | --- |
| `hostInput.enable()` | Returns true. On the next window-owner turn the movie starts polling one FIFO in place of ordinary Key, Mouse and ClipActions delivery. |
| `hostInput.take([filter])` | Returns the kind of one copied event, or zero. Without a filter it removes the head. Filter `false` keeps the last point of adjacent moves in the same direction with the same button. Filter `7` accepts a head resize. Filter `true` accepts a captured release or offers a press for capture. |
| `hostInput.get(name)` | Reads a field of the last copied event, including `dragDrop` on a captured release. `dragKey` reads the current native capture key, or zero. |
| `hostInput.enableResize(minWidth, minHeight, maxWidth, maxHeight)` | Requests native-pixel input and resize events when polling is enabled. Each dimension is a whole pixel in 1–4096. Returns true on acceptance. |
| `hostInput.commitViewport(width, height)` | Publishes a whole-pixel raster extent within the movie's resize bounds. The next render and PPM capture use these dimensions. Returns true on acceptance. |
| `hostInput.publishFrame(revision[, visualOnly])` | Publishes a whole revision in 0–4294967295. A positive revision requests one raster of the current tree. Zero selects continuous rendering. With `visualOnly` set to `true`, keeps the current input scene revision. Returns true on acceptance. |

| Kind | Event and fields |
| --- | --- |
| 1 | Key. `code` is a Flash virtual-key code and `phase` is 1 for press/repeat or 0 for release. |
| 2 | Pointer. `x` and `y` are logical stage pixels. `code` is 1 for primary or 2 for middle. `phase` is 1 for motion, 2 for press or 3 for release. The first touch contact supplies primary-pointer transitions. |
| 3 | Vertical wheel. `wheel` is signed scroll lines, positive for up. `x` and `y` are logical pixels and `control` is the copied Ctrl state at the event. |
| 4 | Committed text. `text` is a counted Unicode string from SDL text input. |
| 5 | Focus. `phase` is 1 for gained and 0 for lost. |
| 6 | Window close request. An opted-in movie handles it as an application event. |
| 7 | Window resize. `x` is the new width and `y` the new height in native window pixels. |

The FIFO holds 128 events. The SDL owner can compact adjacent moves to make
room for transitions. Use `take()` for timestamped ink and `take(false)`
for operations that use the latest position, such as text selection. The
second form leaves button transitions and direction changes in order.
Escape reaches the opted-in movie as a key. Focus loss resets the native
modifiers and is delivered in FIFO order. Movie replacement retires the
previous movie's input events. Methods run on the VM and presentation owner.

After `enableResize`, pointer coordinates use native window pixels. Consecutive
undelivered resizes can collapse to the latest extent. A movie whose layout is
computed by a peer can hold the preceding frame while it waits for approval,
then call `commitViewport` with the acknowledged dimensions. Invalid or
out-of-range method arguments raise an input error. SDL updates the texture on
its owner turn and retains the same window and input queue.

Choose a new positive revision when a complete scene changes.
The player presents the latest revision and reuses that raster during input
polling. SDL expose and device recovery can repaint it. Window extent changes
also trigger a render, and explicit PPM capture renders the current scene.
The paired IDE uses this with [MovieClip snapshots](MOVIECLIP_SNAPSHOT_BITMAP.md).

`publishFrame(revision, true, paneKey, overlay)` makes an owner-local preview
using the pane's positive `_dragRasterKey` and its final transient MovieClip.
While the camera, layout and other clips stay fixed, successive updates can
reuse the same visible backdrop. Submit an ordinary publication to start a new
scene or end the preview. If a compatible backdrop is unavailable, FlashVM
records and paints the complete scene. The raster worker receives detached
commands and retained immutable pixels.

`publishFrame(revision, true, paneKey, pane, rect)` updates a growing preview
inside the marked `pane`. Pass `rect` as `[left, top, right, bottom]` in stage
pixels, with right and bottom excluded. Edges are integers from −65536 to
65536. The rectangle must cover every changed pixel, including antialiasing.
The host combines pending rectangles for this pane and can present a completed
intermediate raster while later samples wait. To cancel or replace the preview,
publish the changed pane without the fifth argument. Layout changes or an
incompatible retained raster can require a complete repaint.

For a round opaque stroke on a stationary canvas, set `rect.sweep` to
`[stroke, rgb, radius, x0, y0, x1, y1]`. The first sample uses the current
publication revision as `stroke`. Reuse it and the same 24-bit RGB and pixel
radius throughout the gesture. Radius is from 0.25 to 128 pixels. Both centers
and the conservative paint rectangle use the same stage coordinates. Keep the
matching preview in the MovieClip so FlashVM can repaint it when the retained
tile or the bounded stamp path is unavailable.

On the asynchronous raster path, `take(true)` looks at the ordered head.
A primary press or a two-contact press remains queued until a matching
`hostInput.drag(key, x, y, rightInset, shelfWidth, shelfTop)` succeeds.
Pass the marked pane's positive key and the copied press coordinates in
stage pixels. For a mouse press, `rightInset` reserves the header controls.
The release is a shelf drop to the left of `shelfWidth` at or below `shelfTop`.
Captured moves update the native preview. A captured release is removed
from the FIFO and returns its pane key through `get("dragDrop")`.
The movie publishes the released position via `publishFrame(revision)`.
That new scene revision ends the capture.

For a remote editor, `MovieClip.getChildDepthAtPoint(x, y)` takes world pixels
and returns the frontmost direct visible MovieClip's depth, using bounds.
`MovieClip.getTextScalarAtPoint(depth, x, y)` uses the TextField at that depth
and returns an insertion position in Unicode scalars, or `-1` outside the
field. `TextField.getScalarCount()` uses the same indexing.
`TextField.setSelectionPreview(anchor, caret, highlightRGB, caretRGB)` stores
scalar endpoints and 24-bit colors for the next draw. Equal endpoints draw a
caret. Either endpoint `-1` hides the preview. The raster draws selected glyph
advances behind the text and the caret over it, clipped to the TextField
viewport. Editing policy, focus and selection ownership stay with the caller.
The preview follows glyph clusters when shaping combines adjacent scalars.

[SDL adapter](../frontend/common/sdl_window.c) ·
[Host methods](../src/styxrpc/player_view_input.inc) ·
[Text geometry](../src/standard/text_display.inc)
