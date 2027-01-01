# Dis IDE AS3 migration roadmap

[Русский](ROADMAP.ru.md) · [Build and launch](README.md)

## Image import in v0.2442

[Import Image](LIBRARY-IMPORT.md) admits a local PNG, JPEG or single-frame GIF
into the root library and places it on the active key. Dis uses the same
bounded image decoders as the player. A rejected file leaves the prompt open.
The native replay checks rejection, import, Undo, Redo and saved SVG records.

## Library placement in v0.2440

The [scene panel](LIBRARY-PLACE.md) places an existing bitmap or MovieClip
in the active layer and exposure. The [AS2 command](../as2/desktop-paired-svg-library-place.as)
supplies the placement defaults. The installed SDL test checks placement,
Undo, Redo and saved metadata. The owner model tests placing a bitmap on a
held frame inside a detached clip, merging the draft and rejecting stale
frame and layer choices.

## Playback start in v0.2438

The [RV64 job for v0.2433](https://github.com/bhgv/flashVM/actions/runs/50647787514/job/156282208014)
passed all six launches and timed out during the JIT onion skin replay.
A [local regression test](../tests/as3-library-model.b) delays the first AS3
snapshot request by 850 ms at 4 FPS. The old timer had reached frame 4 and
stopped before the client could see frame 2. The [pane owner](../dis/bridge/idedeskpane-vector.b)
now starts the [timer](../dis/bridge/idedeskpane-scene.b) after handing off the
first snapshot. Stop also cancels a pending start. The [SDL test](../tests/paired-sdl-as3-onion.c)
reports each transition so a future timeout identifies the last visible step.
Confirmation under QEMU remains open.

## Frame scripts in v0.2437

The [frame editor](FRAME-EDIT.md) follows the [AS2 binding](../as2/desktop-paired-svg-frame-editor.as).
The [installed replay](../tests/paired-sdl-as3-frame-source.c) loads and recovers
a UTF-8 file, edits the focused draft, runs it in Test Movie, saves SVG and exports
SWF 8. The [owner test](../tests/as3-library-model.b) covers playhead movement,
conflicting edits, clearing, undo and merging a nested timeline.

## Timeline fields in v0.2436

The **Frame** shelf menu follows AS2 [labels](../as2/desktop-paired-svg-frame-labels.as)
and [movie timing](../as2/desktop-paired-svg-movie.as). Root scenes and
MovieClips have separate labels and minimum lengths. The stage sets the rate.
The [installed replay](../tests/paired-sdl-as3-timing.c) edits both timelines,
applies a clip and saves SVG. The [verifier](../tests/check_as3_desktop_camera.py)
compares all SVG bytes and checks the frame counts and labels in the exported
SWF 9.

## Window edges and the right shelf in v0.2435

[DesktopSkin](DesktopSkin.as3) applies the [AS2 chrome](../CHROME-ATLAS.md)
to the Scene panel, ordinary windows, tab groups and thumbnails. They share
rounded rims, two shadows and a beveled title. Rail buttons and popup cells
share the same drawing routine. [Submenus](RightShelf.as3) honor explicit XML
rows and arrange other actions by caption width. The [SDL replay](../tests/paired-sdl-as3-chrome.c)
samples both views while opening and dismissing Files. The two SWF stage
sizes and the sets of context commands still differ.

## Editing keys in mixed scenes in v0.2434

AS3 supports root layer and key authoring in scenes with a library,
nested clips and bitmaps. Retiming carries paint, flags and resource
references with the key. Frame labels and scripts stay at their frame
numbers. The right shelf's **Edit → Key options** offers motion and
shape tweening and stops. Root timeline, library and script edits share
one undo history.

## Onion skin and timeline bitmaps in v0.2433

Onion skin follows the AS2 behavior. FlashVM composites different paths
and nested bitmaps from adjacent frames over the current drawing, preserving
transparency. Panning and zoom apply to all frames together. Editing and
picking use the current frame. Export reads the authored timeline.
The overlay resumes after playback stops.
The [installed SDL replay](../tests/check_as3_desktop_camera.py) checks an
opaque backdrop, a vector path, a nested bitmap and playback.

## Source analysis and save in v0.2432

The generated Limbo and ActionScript scanners use deterministic transition
tables derived from the same Coco/R grammars. An AS3 editor exchanges
highlighting and completion through a separate read-only worker. Save and
Quit synchronize the draft while analysis runs. A reply is applied to its
original text, language and revision. The installed SDL replay edits, colors,
completes, saves and closes the 3,652-character source that exposed the delay.
[Source replay](../tests/check_as3_desktop_camera.py)

## Source and terminal scrollbars in v0.2431

The AS3 source editor and terminal reuse the AS2 scrollbar geometry and
capture behavior. FlashVM owns scroll position, viewport damage and Escape
rollback. The [SDL source replay](../tests/check_as3_desktop_camera.py)
checks both axes and release outside the pane with Dis stopped. The same
runner drives a Limbo program to check scrollback and following live output.

## Source outline in v0.2430

The [source outline](README.md#navigate-an-open-draft) ports the AS2
searchable declaration shelf to AS3. An editor's own FlashVM worker serves
both its outline and declaration navigation from the exact live draft.
The SDL replay covers function and type filters, paging, Cyrillic selection,
return navigation and an unsaved rename while Dis is stopped.

## Bézier Pen in v0.2429

The AS3 Pen retains the accepted path on the FlashVM display owner and
updates just the moving span and handle. The [SDL Pen replay](MEASURE.md#bézier-pen)
checks handle motion with Dis stopped, then saves open and closed SVG paths.
On x86-64, the refreshed AS2 and AS3 timeline replays also covered scrubbing,
key moves and copies, occupied destinations and cancellation in both VM modes.

## SVG workspace in v0.2422

The floating Scene palette, rulers and tools use the AS2 layout. Each
document has a local Scene worker. The desktop and its two rails handle
wheel bursts in three resident AS3 workers. The installed SDL replay checks
local navigation while Dis is stopped. Key artwork still opens in a bound
draft. Compare [the rendered layouts and remaining differences](PARITY.ru.md)
before accepting visual parity. Physical input still needs a device run.

## Starting point

Since v0.2307, **Files → Open** goes from an AS3 click to the Limbo dialog
through the existing channel. Cancellation and opening a Unicode workspace
path are verified in the interpreter and JIT. The replay also opens **Files**
with F10, navigates the eligible rows with the arrow keys, runs **Open** with
Enter and cancels the dialog with Escape. **Quit** retires the paired
session. AS3 draws ordinary panes from committed snapshots, switches
focus between two panes and mirrors a local title-bar drag to Limbo.
A corner drag resizes a pane. Subsequent Limbo snapshots preserve its new size
and handle maximization, docking and restoration of ordinary panes. The SDL
replay maximizes a window by double-clicking its title and docks it by dragging
that title to the shelf.
The SDL replay scrolls the table in both directions. The original window
geometry is visible again after the second confirmed viewport.
Dragging the empty table previews horizontal and vertical camera motion.
The SDL replay cancels a held drag with Escape, then verifies committed
motion and a return to the exact original window and shelf positions.
The SVG replay uses Ctrl-wheel to zoom the window and the entire table.
It checks the changed fill area, the restored size and the stationary rail.
SDL touch replay also pinches the table both ways and verifies that the
provisional one-finger drag leaves no pan behind.
Ctrl+G groups documents, the committed tabs select their document, and Ctrl+D
detaches it. The paired replay switches tabs and detaches the active editor.
It also moves, resizes and maximizes the MDI group, then verifies the restored
rectangle and selected tab. The shelf lists the documents in the committed
Limbo order. The replay selects an open document and restores a docked one.
Dragging along the shelf rearranges its cards and Escape restores their
previous order. The SDL replay verifies both directions of reordering
without changing focus. It restores a docked source by dragging its card
onto the table.
AS3 copies the pane's pixels for each source, terminal and SVG shelf card.
Open cards follow changed text, window size and accepted vector geometry.
The SVG replay checks the visible thumbnail during drawing, Undo and Redo.
It then verifies the copied fill while the window is docked, restores it,
closes it and checks the thumbnail of a different document in the reused slot.
**Close** retires the focused document through Limbo and leaves the other pane open.
**Save As** supports cancellation and a Unicode destination. The replay verifies
that **Save** then writes the same source bytes to the new path.
The editor supports local input and selection in two open source panes.
The SDL replay copies, cuts and pastes Unicode through the system clipboard,
checks that empty paste preserves the selection, and compares saved UTF-8.
The same replay finds a Unicode match in the unsaved buffer through Limbo
and verifies replacement of both matches.
SDL replay also cancels one composition without changing the source and
verifies that saving another composition writes only the committed text.
The paired syntax replay checks the generated scanner's colors, discards
suggestions after a draft edit and verifies the exact saved completion bytes.
Each source has a resident AS3 worker. An edit buffer is written through the
editor channel before document commands, with a generation and revision check.
The paired replay edits two documents, checks saved UTF-8 bytes including a
supplementary character, reopens a saved source, cancels dirty close and
confirms discard on quit. A second replay check saves the text after Undo, then saves
the restored revision after Redo and compares both files byte for byte.
Native **Compile** and **Build** use live dependency buffers. The SDL replay
marks an error in the unsaved dependency, fixes it and verifies a successful
build in the log while the workspace files retain their original bytes.
**Run** starts Limbo programs. The paired replay exercises rendered stdout
and stderr, stdin, EOF, and opening and retiring the Inferno shell.
The AS3 replay also builds and runs a SWF in Test Movie, verifies its pixels
and trace, forwards an SDL pointer click and joins the guest on close. The complete
build scenario runs the compiled project from the log and recognizes the frame
produced by the corrected unsaved dependency. The AS3 desktop can
launch and control an IDE-owned Dis debug session and display a read-only
Watch summary. The SDL replay checks entry, a step to another instruction,
restart, stop and acknowledged shutdown in the interpreter and JIT.
The ActionScript debugger launches the compiled SWF and its symbols in a
separate guest. The replay verifies entry, source step, continue, rendered
output, pointer input and guest retirement while stopped. The inspector
selects a frame and shows its copied locals. The same replay stops at a
breakpoint in a nested handler, changes frames, clears the breakpoint and
resumes. The source view selects the exact compiled Unicode line.
Apply compiles an edited snapshot, keeps the old stop on an error and
adopts a replacement at entry after restoring mapped breakpoints. The
replay verifies these transitions and unchanged workspace file bytes.
Watch opens copied object fields and fetches further pages at the same stop.
The SDL replay checks an array member beyond the first snapshot, rejects an
invalid edit and reads a valid replacement from the next VM snapshot. Build's
Attach command binds a separate FlashVM through Limbo. The replay starts,
steps and detaches the target. Its own controller verifies the retained stop
and resumes the target independently. The AS3 desktop opens the attached
FlashVM's embedded sources before Start and selects the exact line at a
breakpoint. The local Debug Movie switches between the timeline and a worker.
The SDL replay pauses the worker, returns to the running timeline, then
recovers the same worker stop. The attached FlashVM replay also switches
between a stopped worker and the running timeline, pages a stopped object
and clears and sets source breakpoints from the embedded viewer. The Dis Watch
replay rejects an invalid scalar, writes a valid one at the retained stop
and verifies that a subsequent source step uses that value.
Dis Watch also appends consecutive pages of a named array. SDL verifies a
value beyond the initial copy and checks that the queried pages are refreshed
after a step in the same frame. The Build menu opens the native execution
profile and StyxRPC diagnostics in separate read-only panes. The SDL replay
copies the reports and checks their owner CPU and transport turn counters.
The AS2 scenario requests the same reports through its desktop command lane
and checks the two counters in the published panes with SDL enabled.
The AS2 Dis Watch regression restores the same pin and source tab after
Apply, Step and Continue in both modes. Continue carries the retained Dis stop when the layout changes during a
rebuild. The native x86-64 replays passed in both modes for the keyboard and
pointer workspace flows, Dis Watch paging, Debug Movie Apply, object Watch
and guest task switching. Physical gesture acceptance remains open. The full AS2 IDE supplies the
working baseline. Earlier extended AS2 checks recorded
a paired-scenario timeout and an SVG scrollbar rendering error. The standalone
AS2 `live-movieclip-tree` check also fails to reach its success movie in the
interpreter on v0.2326. The same failure remains in v0.2327.
During the v0.2369 checks, the AS2 scene-list replay exited at step zero in
two runs, once with an SVG worker error. A clean rebuild passed both
modes. The v0.2368 comparison passed both modes twice.

The AS3 vector pane receives counted Limbo snapshots. Its resident worker
validates paths before the desktop paints them. SDL opens an SVG with straight
and curved contours, draws a brush stroke, uses Undo and Redo, saves and reopens
the SVG, then opens another document in the retired slot. The SVG tools switch
between Brush and Pen, select the ink color and change the width. The replay
saves a Pen stroke and checks its quadratic centerline, color and width.
The rectangle and ellipse tools show a local preview while dragging and send
the two endpoints to the document owner. The SDL replay checks both saved
paths. Save and Save As target the exact vector document generation across
layout updates. The line tool appends segments at the previous endpoint and
ends the current figure on command. The SDL replay checks a connected polyline
and a separate segment in the saved SVG. **Files → SVG** starts a blank
vector document through Limbo. The selection and node tools use the
same Limbo model and copied handles. The replay moves a selected rectangle,
moves one node and verifies both edits in the saved path. The same replay
switches the fill on for the ellipse, then clears it. It also splits the
edge after the selected anchor and verifies the new midpoint in the saved
path. It removes a selected anchor and restores it with Undo before
checking the saved contour. It holds a selected outline and node anchor
on screen before release and verifies cancellation with Escape. Resize
about the opposite corner and rotation about the center also appear before
release and cancel without changing the saved path. The node toolbar uses
the existing break, join, line, curve and tangent operations. SDL selects
two adjacent anchors with Ctrl and verifies the cubic coordinates after
saving. The exact appearance prompt applies six fields in one history entry. SDL
checks invalid input, Undo, Redo and both gradients in the saved file.
AS3 renders the native SVG format’s independent fill and stroke opacity,
stroke color and two-stop gradients. SDL checks the blended colors and
both ends of a gradient before Save As and after reopening the saved file.
The selection gutter edits fill and stroke opacity independently. SDL
checks both values, Undo and Redo, Cut/Paste through the IDE clipboard,
the saved SVG and the reopened raster.
The palette edits the selected fill, stroke and gradient endpoint. SDL
checks gradient removal and restoration, then compares both saved gradients.
AS3 displays and scrubs held exposures in root scenes with flat vector
layers. SDL checks forward and backward navigation across a labeled key,
layer visibility and byte-exact Save As. The same scenario plays the held
frames and checks playback. SDL verifies both tinted adjacent exposures
and their removal without changing the saved scene. SDL also hides a visible
layer, checks Undo and Redo, reveals a hidden layer and reopens the saved SVG.
The replay compares layer flags and the regenerated cover. SDL inserts a
held key, clears and removes it, checks Undo and Redo and reopens a saved
blank exposure. SDL also verifies two directions of layer reordering, Undo
and Redo, insertion and locking, saved metadata and the reopened cover.
The AS3 replay shifts a key in both directions, duplicates it onto an adjacent
frame and checks the frame label and saved rows. SDL rejects a duplicate
layer name, applies a unique one and checks layer deletion through Undo,
Redo, Save As and reopening. SDL drags a key across the visible page,
previews a free and an occupied destination, cancels with Escape, moves the
key, checks Undo and Redo and duplicates it by Ctrl-drag. SDL scrubs and plays
a vector MovieClip through its one-frame parent, including a shared definition,
blank key and loop, and verifies byte-exact Save As. The same kind of scene
exports a CWS 8 through SWL. The replay verifies exclusive creation, root
labels and both linked sprite timelines. An independent player renders the
three nested key states in both execution modes. SDL samples motion and
same-topology shape tween midpoints. The independent player checks both
interpolated positions in the exported SWF. Test SWF opens a mixed vector
and embedded bitmap group in the isolated guest, also available from its
static cover. Both host modes exported identical bytes and the independent
player verified the group name and registered bitmap and vector positions.
The frame compiler preserves root and nested AS2 actions and linked frame
buttons in the exported movie. An independent player verifies all three
in both modes. SDL and the independent player also sample an unequal
contour with reversed winding and an extra curved span. Nested authoring
remains open.

The cold-start screen offers Open, Help, new AS1, AS2, AS3, Limbo and SVG
documents, and five app-owned recent-file slots. The SDL check cancels Open,
dismisses the screen and, after Save As in a normal session, restarts the
desktop and copies the source from the reopened recent document. AS2 and AS3
both run their startup checks in the interpreter and JIT. AS3 reads
the installed bilingual tutorial volumes and replays their diagram rows.
SDL opens the first lesson from the startup screen, checks a diagram
pixel and copies both translations with Ctrl+C in each VM mode. A fresh
desktop restores the language last saved by the workspace owner.

SWL binds a sprite definition to an AS3 class in a SWF 9 plan. An
independently built movie ran the attached constructor once on the placed
instance in both VM modes. **Test AS3** builds the scene with its stored
AS3 variants. SDL checks the placed instance's frame script by its pixels,
then verifies export to a new SWF 9 with the same class binding.
The right shelf now uses packaged XML descriptors chosen by the active
window. The desktop has its own New, Tasks and Setup menus. The scene
descriptor exposes both SWF versions for test and export.
The desktop View descriptor exposes rectangle zoom, independent scale and
position reset, and bulk minimize and restore. SDL checks the resulting
geometry and visibility while keeping the SVG unchanged in both VM modes.
The desktop New menu offers AS3 SWF 9 and Limbo application drafts.
SDL creates and runs the AS3 draft from the shelf in both VM modes
without writing it to the workspace.
Shelf XML now supports multi-control rows and a live scale readout.
SDL checks both buttons in the same row and the readout as the scale changes.

The AS3 graphics pane opens separate AS1, AS2 and AS3 MovieClip editors
from a native secondary click and the right shelf. Apply checks the
selected dialect and updates its source in the scene. A standalone SVG
path can become a one-frame MovieClip with an independent registration.

The AS3 scene build preserves root and nested stop markers and linked
frame buttons. An independent player verifies held playheads, the attached
first-frame script, and jumps within the clip and to the root. Both VM modes
produce identical SWF 9 bytes through the right-shelf export.

The AS3 object menu wraps a visible vector path in a placed clip as a
nested definition. It opens separate sources of the child at the pointer.
SDL creates a child, saves the SVG, reopens it and edits the child's AS3
source in both execution modes.

The AS3 Setup shelf offers Slate and Ink themes and a retained editor font
size. SDL checks the new shell colors and glyph size, restarts the workspace,
and compares the original source bytes in both VM modes.

The AS3 Setup shelf selects English or Russian for the shell, welcome
screen, shelf and object menus. The SDL replay compares the localized
caption before and after restart together with the saved theme and font.

The AS3 desktop acknowledges native window close after resolving the
file field or dirty-editor confirmation. SDL tests a file dialog and a
dirty source, including Cancel followed by Discard, in both modes.
One installed x86-64 replay opened the same SVG over inherited Styx
sockets in the sequence AS2 → AS3 → AS2 in both VM modes. Repeat runs of
the classic view still need stabilization.

The goal is to port the interface to `ide/as3` while preserving user
workflows. Limbo/Dis owns the workspace, documents, compilation and
debugger. Commands travel through the existing typed channels. AS3 owns
presentation and local interactive state. The same bootstrap accepts both
presentation packages. SWF 9 is the AS3 target.

## Work and acceptance

| Stage | Deliverable | Acceptance |
| --- | --- | --- |
| 1. Working buttons and menus | Connect the existing menu controls to the stock Limbo dispatcher. Start with **Files → Open**. Wire other entries as their windows and services become available. Add keyboard navigation, disabled/busy states and acknowledgement or cancellation handling. | Each click or keystroke sends one request. Exercise repeated clicks while a request is pending, menu dismissal and file-dialog cancellation. |
| 2. Scene and windows | Consume the stock presentation snapshots. Port window creation and retirement, focus, z-order, drag/resize, scrolling, tabs, shelf and MDI/SDI. | Open two windows, switch focus, move and resize, minimize and restore, close one. Local drag continues while Dis is suspended. Reject stale snapshots for closed windows. |
| 3. Documents and editor | Port file dialogs, Open, Save, Save As and unsaved-change prompts. Add source editing, caret and selection, Unicode and IME, clipboard, undo/redo, search/replace, syntax, completion and diagnostic navigation. | Edit, save and reopen two files with Unicode names and contents. Compare saved bytes. Check cancelled close and receipt of syntax/completion only for the current revision. |
| 4. Build, run and terminal | Port Compile/Build/Test/Run, diagnostic and log panes, and the Inferno terminal. Build from live buffers and VFS sources. Route standard streams and task shutdown through the existing services. | A project with an unsaved dependency first reports the expected error and runs after correction. Exercise terminal stdin, stdout, stderr, cancellation and EOF. |
| 5. Debugger and inspectors | Port breakpoints, stepping, pause, continue, Stop/Restart, stack, locals, Watch, source navigation and rebuild/apply. Add guest movie attachment and crash reporting. | Step through a compiled project and verify Watch across a new stop and a rebuild. Check acknowledged retirement of requests and owners on Stop/Restart and guest close. |
| 6. Vector and scene authoring | Port SVG viewing and editing, pointer and node tools, brush, selection, layers and history. Then port MovieClip, timeline, keys, onion skin, playback and SWF export. | Edit a drawing with undo/redo, save and reopen it. Build a scene with labels and a nested clip, then verify its frames, playback and export. |
| 7. Help and everyday desktop | Port the welcome screen, help, lessons, recent files, theme and language settings, zoom, fonts and other shell actions. | Launch with an empty workspace and again with saved settings. Check keyboard, mouse, zoom and touch on available target configurations. |
| 8. Comparison and release | Run the same workflows in both packages, compare behavior and measure both under the same load. Make AS3 the default and retain the AS2 launcher path. | Verify installed packages, the regression matrix, timings and the switch back to AS2. |

The AS3 right shelf opens the MovieClip catalog, including unplaced
definitions. A native SDL replay edits a nested timeline and its key artwork,
then saves, reopens and exports the scene as SWF 9 in both modes. The same
catalog opens static clip artwork for editing while keeping its linkage,
scripts and placements. Native Close also retires a paused Dis session with
a Watch page request queued.

The nested timeline snapshot keeps embedded bitmap placements in paint
order. A paired SDL replay sees the PNG above its contour, moves its key,
applies a path edit, reopens the SVG and verifies the unchanged PNG in SWF 9.

The AS3 recovery panel opens a retained report, shows the selected source
excerpt, pages the full text, copies from a later page and records the exact
dismissed report. The native SDL scenario verifies both VM modes.

Native Close during an attached FlashVM Watch page request acknowledges
desktop shutdown. The replay verifies that the attached VM retains its stop
and can continue through a fresh debugger fid in both VM modes.

The AS2 SVG worker sends command and reply payloads through local queues.
Each side publishes only its own sequence number. This fixes a captured
command conflict before the document's first painted frame. The
[installed startup check](../tests/check_installed_svg_startup.py) opens the
same SVG in AS2, AS3 and AS2 again through the stock local pair launcher.

The local Dis Watch offers **Restart** and **Stop** while a page request is
outstanding. The desktop waits for the Watch reply and a complete layout
before sending the lifecycle action. The SDL replay checks a fresh entry
stop, opens the same array in the restarted task and stops it with a second
page request queued. Another replay stops the task during a scalar write.
A separate local Debug Movie replay closes the stopped SWF guest during a
Watch page request and starts another guest from the same source.

The native DesktopIDE build produces both presentation movies, and the
installer places them in `desktop-ide` and `desktop-ide-as3`. Each includes
its own launcher and uses the same sibling VM packages. The Linux x86-64
SDL acceptance exercises AS2, AS3 and the switch back with both engines.

With `--gestures`, the installed startup check verifies the SWF 8 and
SWF 9 headers, then waits for the SVG fill to grow and return to its original
area after Ctrl-wheel and a two-finger pinch. The two pinch directions lift
different fingers first. AS2 now decodes signed table and pane positions
from 16-bit halves. On x86-64, a negative pan previously moved the table
by an extra −2³² pixels and aborted raster capture.

The [Dis replay](../tests/check_as3_desktop_dis_debug.py) closes the native
window during a scalar write or restarts and reads the new task's initial
value. The [guest replay](../tests/check_as3_desktop_playback.py) closes a
Debug Movie during an array write and starts a fresh guest. The
[attachment replay](../tests/check_as3_desktop_attach.py) requests window
close while installing a breakpoint. A new debugger handle verifies the
retained stop and the installed line, clears the breakpoint and resumes.
These SDL replays passed in both VM modes on Linux x86-64.

Run the [installed matrix](../tests/check_desktop_packages.sh) from the
repository root with `bash ide/tests/check_desktop_packages.sh "$(uname -m)"`.
On Linux x86_64, aarch64 or riscv64 it builds with the workspace compilers,
verifies both runtime ELF headers and the SDL probe, then exercises the
installed launchers. Use shared SDL2 2.26+ development files with
`sdl2-config` on PATH. Set `SDL2_DIR` to the SDK's CMake directory outside
Debian-style installations. Optional arguments after the architecture are
the build directory, installation directory and per-launch timeout in seconds
(defaults `build/desktop-matrix`, `out`, 45). Use a separate output directory
while an installed player is running. A wrong architecture or missing
acknowledgement fails the check. [CI](../../.github/workflows/desktop-packages.yml)
uses native x86-64 and arm64 jobs and an emulated RV64 userspace. All use
SDL dummy. Record physical input and timing independently.

The [inspector shelf](InspectorShelf.as3) shares the keyboard command
dispatcher with ten XML profiles. The [descriptor check](../tests/check_inspector_shelf.py)
checks both languages and all 49 action names against the handler table.
Run the Dis, Debug Movie and attachment replays above with
`--inspector-shelf` to click the controls. Omit the option for keyboard input.
The replays compare actual Watch data, copied source lines, stopped tasks
and acknowledgements. The [installed matrix run](https://github.com/bhgv/flashVM/actions/runs/50541220692)
passed the native x86-64 and arm64 launcher checks at v0.2406.

[Timing procedure and hardware checklist](MEASURE.md)

Menu **8** and `./8.sh` default to AS3. This also works with a standalone
`desktop-ide-as3` package containing the movie and Dis modules. Select **8a**
or run `./8.sh --as2` for AS2. The installed `run-desktop-ide.sh` accepts
`--as2`, `--as3` and `--assets DIRECTORY`. The last selection wins.
Compiler-free builds and standalone AS2 packages start AS2.

At the owner’s request v0.2409 selects AS3 ahead of hardware acceptance.

[AS2 and AS3 comparison (Russian)](PARITY.ru.md) tracks confirmed gaps.

In v0.2420 [Find across files](SEARCH.md) scans subdirectories and offers
a visible cancel button. The [timeline](README.md) pages locally during a
drag, supports copying the first key and has first and last frame buttons.
The SDL scenario `check_as3_desktop_svg.py --key-drag` moves the copy back,
checks the saved scene and reopens it in both engines. The Dis service
reuses encoded geometry for the selected contour. Long paths still have a
visible delay before acknowledgement.

**Remaining acceptance**

- Verify zoom and physical touch before release.
- Repeat timing on physical targets and check the latest installed packages on riscv64. The [v0.2430 replay](https://github.com/bhgv/flashVM/actions/runs/50633205737/job/156236512615) passed all six launches under QEMU.

## Checks for each stage

- Build the AS2 and AS3 presentations with repository tooling. The AS3
  path uses `desktop-as3-build.dis`, FIR and SWL. Implement a missing
  compiler, AVM2, channel or rendering capability with the first control
  that needs it and add a focused regression check.
- Launch the full AS2 package and current AS3 package through the shared
  bootstrap. For each migrated workflow, compare interpreter and JIT
  behavior. Check visible state, channel replies and lifecycle separately.
  Apply the same acceptance scenarios to both versions as they are ported.
- Keep a separate `asinc` owner per window, isolated Test/Debug guest VMs
  and rendering from exchanged snapshots. Check cancellation, closing
  a window with work pending and acknowledged owner retirement.
- Commit verified slices to `master`. Close a stage when the whole workflow
  passes. Record reproducible AS2 failures separately with their command
  and result.
- Compare matching workloads with the same features and input data. Use the
  same host and VM mode to measure time to a usable window, input-to-display
  latency, p95 frame time and peak memory. Run final acceptance on x86-64,
  arm64 and riscv64. Record hardware input results separately from replay
  and SDL dummy.

[IDE architecture](../ARCHITECTURE.md) ·
[Editor channels](../EDITOR-CHANNELS.md) ·
[Compiler service](../COMPILER-SERVICE.md) ·
[AS3 rail check](../../flashVM/tests/avm2_desktop_toolbar.cpp) ·
[Paired launch check](../tests/check_paired_desktop.py)
