[v0.1726: cubic model, updated fitting/picking / Безье и новые правила](../docs/releases/v0.1726.md)

[Brush splines and viewport](VECTOR-VIEWPORT.md)

[Object/node editing](VECTOR-EDITING.md)

[Layers, symbols, images and timeline](SCENE-AUTHORING.md)

[Illustrated lessons](tutorials/README.md) · **Help → Tutorials** in the IDE.

# MDI vector editor: drawing and SVG

[Русский](VECTOR-EDITOR.ru.md) · [Entry points](ENTRYPOINTS.md) ·
[Desktop](DESKTOP-WORKSPACE.md) · [Example](dis/examples/vector/README.md)

Implemented in v0.1696, expanded with screen controls and SVG interoperability in v0.1697: a new independently owned vector document type inside
menu **8**, the existing MovieClip IDE. Choose **Files → SVG** on the right, or press
**Ctrl+Shift+N**. Each command creates another MDI window, up to the existing
combined eight-window limit. Text editors, vector documents, Help and console
coexist. Window movement, max/normal, desktop zoom, thumbnails, docking and
revealing use the existing layout owner. A thumbnail contains the actual paths.

Each paired window has an AS system thread for its document, tools, camera and
history. SDL events wake the workers independently of SWF frames. FlashVM owns
the live MovieClip tree and draws cubic paths directly. DisVM owns the mounted
files. Open reads a file snapshot; Save writes a frozen document after checking
the revision. Ordinary drawing sends no point events or pixel buffers over the
transport.

![Actual MovieClip vector window and thumbnail](assets/vector-v0.1718.png)

## Drawing

The left palette contains the drawing, object and node tools and the history
controls. The right palette contains colors or node commands. The paper has
logical coordinates from 0 to 1000 horizontally and 0 to 600 vertically. The
window, the table transform and the document camera all contribute to pointer
placement.

A brush draws a vector stroke as the pointer moves. On release a separate
AS thread fits the editable outline, and the document thread commits it.
It uses cubic caps and walls where possible and
vector capsules for crossings and tight turns. A straight stroke crossing an
entire fill can cut it into vector pieces.

| Key | Action |
| --- | --- |
| B | Brush: filled round nib |
| P | Pen: stroked centerline |
| R | Rectangle from opposite corners |
| E | Ellipse from opposite corners |
| L | Straight line |
| 1–6 | Blue, red, green, ochre, black, purple |
| F | Toggle same-colour interior fill for closed figures |
| + / - | Stroke width 1..32 in document units |
| Ctrl+I | Edit the selected object's ID |
| Ctrl+Z / Ctrl+Y | Undo/Redo the whole committed gesture |
| Escape | Cancel an uncommitted gesture |
| Ctrl+S | Save SVG; choose a path if untitled |
| Ctrl+Shift+S | Choose another SVG path |
| Ctrl+O | Read supported SVG into the active clean vector document |

A press on the paper captures the current drawing until release or
cancellation. Undo and Redo keep up to sixteen immutable snapshots each. A line
figure can span several gestures and commits as one history entry when finished
or closed. Preview geometry stays out of the stored SVG. Zooming and tool
selection leave the document revision unchanged.

## Edit several objects and their appearance

The left rail starts with **Pick objects** and **Edit nodes**, followed by the
drawing tools. Hover an icon for its name. The bar above the rulers shows
**X**, **Y**, **W** and **H** for the selected artwork and provides shortcuts for
snapping, setting zero and opening Style. When editing nodes, the same bar
shows node operations. Color swatches stay available on the right.

Use **Obj** to pick the painted artwork. Ctrl-click adds or removes a figure.
Drag a rectangle from blank space to enclose figures on the current layer.
Drag the selection or use its shared corner and rotation handles. The gesture
is one Undo item.

For one selected figure, the round handle marks its rotation center. It starts
at the middle of the bounding box. Click the handle to highlight it, then drag
it to the new center. It snaps to the middle and corners of the box. **Snap
guides** adds guides and the ruler zero axes. **Snap nodes** adds contour nodes
and other figures' centers. The top rotation handle and exported SWF both use
the new center. Saving the project preserves it.
Dragging from any part of the center handle keeps the initial pointer offset.
Bringing the handle back before releasing the pointer leaves Undo untouched.
The rotation handle shifts sideways when it would overlap the center.

Open **Scene → Layers → Objects** for alignment and Boolean operations. **Union**,
**Subtract** and **Intersect** operate on filled paths and retain the bottom
operand's ID and style. **Subtract** removes the upper operands from the bottom
one. The result uses editable line segments sampled from the original curves.

Click **X**, **Y**, **W** or **H** above the rulers to select and edit the
number in place. Enter a whole number in page units. Press **Enter** to apply,
or **Tab** or **Shift+Tab** to apply and move to the next or previous field.
**Esc** or clicking outside discards unsubmitted input. The field stays open
with an explanation if the change is refused. X and Y set the selection's
upper-left corner relative to the ruler zero. W and H resize it from that
corner. The **Objects** panel also offers **ΔX** and **ΔY** for signed shifts.

The rulers sit above and to the left of the canvas. Each numbered interval has
nine small ticks, with a longer tick halfway across. Drag from the top ruler
to create a horizontal guide, or from the left ruler to create a vertical guide.
**Set zero** or the rulers' shared corner lets you pick a
new zero on the page. **Snap guides** and **Snap nodes** independently enable
snapping during supported path and selection gestures and when setting the ruler zero.
**Clear guides** removes
all guides in the current pane. Ruler settings belong to the open pane. The
separate **Test Movie** window can cover the editor until you move it. Opening it
keeps the editor's viewport, guides, rulers and scrollbars in place.

**Style** opens a visual window for the selected paths. Choose **Fill**,
**Stroke** or **Gradient** and adjust the RGB sliders. **Gradient** supplies
the second color of a horizontal fill. **None** removes the chosen paint.
The width and two opacity sliders work independently. Click **Apply** to commit
one edit, or **Cancel** to discard the draft. The style survives SVG and SWF
export.

Values opened from the **Objects** panel and movie timing use a separate
property window. Use **−/+** to step through values, then **Apply**. The
frame-target window can choose the current frame or step through frame labels.
Names and labels remain editable as text in the property window.

## Object IDs

Choose **Obj**, select a path and click **ID** under the color swatches.
**Ctrl+I** opens the same field for a selected object. Type a name like
`hero.sprite`, press **Enter**, then save with **Ctrl+S**. To remove an ID,
clear the field and press Enter. **Esc** dismisses the field. Undo and Redo
apply to the name change.

Names are unique within each SVG, case-sensitive and up to 64 characters.
Start with `A–Z`, `a–z` or `_`, then use letters, digits, `_`, `-` or `.`.
Moves and node edits preserve the name. A named object keeps its own
geometry when the brush paints across it. A pasted copy gets an empty ID
if its name already belongs to another object in the destination.

Save writes the name as a standard SVG `id` on the path. Use
[`findSVGObject`](SVG-FIND-OBJECT.md) for a live clip in ActionScript or
[`Idevector.findshape`](SVG-FINDSHAPE.md) for a saved path in a Limbo script.

Use the selection's context menu to turn one or more objects into a shared
MovieClip. Its artwork and AS2 source have separate editors in **Library**.
[MovieClip authoring and linkage](MOVIECLIP-AUTHORING.md)

## SVG files and refusal policy

A launcher document ending in `.svg` starts as a vector owner automatically:

```sh
sh out/desktop-ide/run-desktop-ide.sh --document /absolute/path/to/drawing.svg
```

The editor opens its own canonical SVG and normalizes supported ordinary SVG.
Ordinary SVG can contain nested groups, inherited paint, affine transforms,
SVG arcs and fractional coordinates. Group transforms are applied to the
child paths, keeping their IDs. The editor fits the viewBox to the logical
page and rounds imported coordinates to its grid. Arcs become editable cubics.

Canonical SVG uses the following form.

- One `svg` root, optional standard xmlns, width1000, height600 and
  viewBox=`0 0 1000 600` (omitted dimensions use that same logical page).
  A self-closing empty root is accepted too.
- Optional UTF-8 BOM, XML1.0 declaration with UTF-8 encoding/standalone metadata,
  and well-formed inter-element XML comments. These non-rendering annotations
  are normalized away by canonical Save; they never execute/load resources.
- Self-closing `path`, `rect`, `ellipse`, `line` elements, with unique quoted
  supported attributes and whitespace between attributes.
- An optional unique `id` on each supported element. Primitives retain it
  when normalized to paths.
- Absolute explicit `M`, `L`, `Q`, `C`, `Z` path commands, open and closed subpaths, integer
  coordinates inside the page. Exactly integral decimals such as100.000 are
  accepted without rounding. Each repeated segment needs its command letter;
  separators are whitespace. No nonzero fraction/exponent/relative/comma shorthand.
- RGB colours `#rrggbb` or `none`, with independent fill and stroke colors and
  optional opacity. Default fill is black, default stroke absent. Stroke width
  is 1..32; fill-only paths disable their native stroke.
- For primitives: x/y/width/height, cx/cy/rx/ry, or x1/y1/x2/y2 respectively.

Unsupported elements and attributes, CSS, DOCTYPE, entities and unsupported
processing instructions receive a transactional import refusal. The reader
checks the logical page and the document geometry budget before publishing.

Export writes deterministic ordinary SVG paths; every file exported by this
implementation roundtrips through its reader. Reading builds a new document
before adopting it. Dirty documents refuse Open. A successful Open advances the
pane revision, resets history and marks the adopted document clean. Save adopts
the destination and saved revision only after a successful complete write.
Filesystem writes may block the VM owner and are checked overwrites, **not atomic
replacement/fsync**: an I/O failure can leave a partial destination file. The
original in-memory artwork remains available for another Save.

## Limits

The document can contain up to 32 paths and 16,384 commands in all, with at
most 4,096 commands per path. The file reader allows up to 1 MiB of UTF-8 SVG.
The AS worker publishes ordered path fragments to the FlashVM display-list
owner and sends a complete document to the file owner at a file operation.
Portable Dis modules can still use the separate copied drawing protocol.

## Verification and sources

- [Model](dis/bridge/idevector.b) / [interface](dis/bridge/idevector.m): real gesture,
  raw samples, post-release fitting, dot, figure, immutable history and SVG logic.
- [Model regression](dis/tests/idevector_test.b): roundtrips, common primitives,
  malformed/unsupported/truncated input and atomic quota refusals.
- [Paint regression](dis/tests/idepaint_test.b): Pen centerline, Brush fill/hole,
  queued raw strokes, connected union and immutable Undo masks.
- [Owner regression](dis/tests/idevectorpane_test.b): independent vector panes,
  revision-bound preview, dirty file refusals and acknowledged shutdown.
- [Native admission](../disVM/runtime/test_desktop_vector.c): fragment order,
  tickets, bounds, command checks and refusal of incomplete commit.
- [Actual UI replay](../disVM/runtime/test_desktop_vector.py): real Dis input,
  MovieClip curve/fill pixels, Undo/Redo, SVG Save/Open and direct `.svg` launch.

Interpreter and JIT dispatch are checked separately. Replay/pixel tests are not
physical-device acceptance or a measured input-latency benchmark. The existing
lazy Coco/R text-colour service remains independent of this vector document model.

## Portable preview, fill and Pen (v0.1718)

Fill is a closed-shape preference, not a scheduling switch. It cannot fill an
open Pen centerline or unfinished Line figure. Pen is now in the left tool column,
not the rightmost old tile. Fill → Pen and colour changes have native SDL and
real Dis/SVG/pixel regression coverage.

`editor_primitive.h` builds the temporary geometric outline;
`editor_xor.h` performs reversible destination inversion. XOR uses ordered dirty
tiles rather than caching a destination-dependent operation as an alpha bitmap.
Ordinary committed drawing returns to retained object images after release.
The first cache-mode transition can repaint the viewport; following updates
compare old/new contour bounds and update damaged tiles. This is asynchronous to
SWF frames; no physical latency/FPS measurement is claimed.

`idevectorchain.b` owns connected figures and `idevectorlabels.b` owns captions.
The private vector UI header keeps six words; fill word bit0 is the preference,
bit1 marks an unfinished Line. Rebuild the model, pane owners and native adapter
together. This extends private UI metadata, not SVG/SWF/Dis/FIR file formats.
