# Portable vector model example and starter SVG

[Русский](README.ru.md) · [Full editor guide](../../../VECTOR-EDITOR.md)

The actual editor is inside **menu8 → Draw** (or Ctrl+Shift+N), not a separate
native drawing demo. Max/N makes the active vector window larger. B/P/R/E/L select
brush/pen/rectangle/ellipse/line,1..6 change colour, F toggles figure fill, +/- changes
width. Ctrl+S/O saves/reads SVG; Ctrl+Z/Y undo/redo a whole gesture.

Controls in v0.1718 are vertical: tools/Undo/Redo/size/Fill/Finish on the left,
colours on the right. +/- changes brush diameter (1..32); primitives use thin
one-unit outlines. Each new Line drag continues the last vertex until Finish;
release near the first node closes the figure and allows Fill. The whole figure
is one Undo unit. Native XOR previews send no per-motion Dis proposals.

Brush keeps raw input while drawing, then vectorizes a filled nib boundary. Pen
keeps a stroked centerline and smooths it after release. The interactive owner
uses a separate Limbo process for refinement; this small library example calls
`pointer` synchronously. See the full guide for precision, quotas and worker
ownership.

## Open the supplied drawing

```sh
sh out/desktop-ide/run-desktop-ide.sh --document "$PWD/ide/dis/examples/vector/starter.svg"
```

In the installed package use its `examples/vector/starter.svg` instead. The `.svg`
suffix selects a real vector owner on startup. Its editor window and thumbnail
render the same actual MovieClip paths.

`starter.svg` now includes an XML1.0 UTF-8 declaration and explanatory comments.
The v0.1697 reader accepts them as non-rendering metadata and omits them during
canonical Save. Here is the complete explanation of its drawing source:

- `svg` declares the standard namespace and a1000×600 logical viewBox, matching
  the model. Width/height do not depend on the current desktop/window scale.
- The blue `path` is unfilled, has stroke width12, starts at(100,120), then uses
  two explicit quadratic commands with one control/destination each. The final
  line preserves a straight release segment. These are generic authoring paths,
  not animation instructions.
- The red `rect` has opposite corners(120,340)/(380,500). It is fill-only: no
  stroke attribute means no native outline. Import turns it into a closed path.
- The green `ellipse` has centre(650,420), radii140/90 and width12. Import turns
  it into the model's four cubic Bézier segments. Save writes those ordinary paths.

## Compile and run the fully commented Limbo example

[main.b](main.b) comments every code line. It uses the same Idevector model as
MDI panes, commits a continuous blue curve and a filled red ellipse, writes a
real SVG with exclusive creation, reads it back and compares canonical output.
No UI, foreign emu, external SVG library or host Python is needed at runtime.

Build products include `vector-demo.dis`. From a fresh working directory:

```sh
package=/absolute/path/to/out/disvm-runtime
mkdir vector-example-work
cd vector-example-work
"$package/disvm" --no-jit "$package/vector-demo.dis"
```

Expected: `PASS vector example: vector-example.svg, two paths, exact SVG roundtrip`.
Open that file with the actual IDE or a normal SVG viewer. The example refuses to
overwrite an existing file; use another fresh working directory for another run.
`--jit` selects real guarded JIT dispatch instead of the interpreter.

To rebuild from the installed source and matched headers:

```sh
cd /absolute/path/to/out/disvm-runtime
./limbo-native -I include/limbo -o vector-demo-local.dis examples/vector/main.b
```

Run this module by absolute path from a fresh working directory as above.
The native bootstrap is temporary build tooling; the example itself runs as
portable Dis bytecode. This is not full semantic compilation by our own Limbo→FIR
frontend. Do not mix modules/headers from older packages after the pane interface
extension.

## Ownership and limits

The example owns its document and immutable path/history arrays. MDI uses one
separate Limbo controller per vector pane and only typed-channel presentation.
The SVG subset/resource limits and incomplete I/O caveats are listed in the
[guide](../../../VECTOR-EDITOR.md). It does not silently load unsupported SVG,
perform boolean paint union, implement node selection or animate the drawing.

## Geometry transfer (IDE 0.7.4)

When this owner is used by the MovieClip desktop, notified snapshots share a
small header and cached immutable body. A separate Limbo sender and native broker
per pane perform fragment encoding/delivery. Opening a second large SVG exercises
an independent stream; ordinary input/control ports remain distinct. Complete
scene publication still waits for every declared stream. Update all runtime and
Dis modules together. See [the transport contract](../../../BULK-GEOMETRY.md).

[Line/Fill/Pen fixes and tests / Исправления инструментов](../../../../docs/releases/v0.1716.md).

[Connected figures and XOR / Составные фигуры и XOR](../../../../docs/releases/v0.1718.md).


## Cubic model and post-release fitting

See [v0.1726 geometry contract](../../../../docs/releases/v0.1726.md) for cubic
SVG C commands, both editable handles, four-segment ellipses, asynchronous brush
fitting and screen-space selection tolerance. The legacy blue example deliberately
retains Q commands to demonstrate coexistence with the new cubic model.


[cubic.svg](cubic.svg) is a commented four-anchor ellipse expressed directly with
SVG C commands. Open it with `run-desktop-ide.sh --document /absolute/path/cubic.svg`,
select Objects, then Nodes to move either control independently; Save retains the
four cubic commands and no handle overlays. The installed package includes the
same example under `examples/vector/cubic.svg`.
