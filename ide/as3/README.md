# Dis IDE AS3 presentation

[Colored PLY models in the IDE](../tutorials/viewer-3d-ply.md)

[Shared IDE and player file dialog](FILE_DIALOG.md)

[Learn ActionScript 3 from scratch](course/README.md)

[Русский](README.ru.md) · [Migration roadmap](ROADMAP.md) · [Find across files](SEARCH.md)

## Workshops and API references on the right shelf

Choose a course or its reference from **Help**. You can also find the chapters in
**Tutorials**, search by text and switch between EN and RU.

| Task | Guided examples | API |
| --- | --- | --- |
| Pass a C function, read the stack and close the module | [Native C](../tutorials/native-c-start.md) | [Calls, values and modules](../tutorials/native-c-api-callback.md) |
| Implement an AIR extension with state and notifications | [AIR ANE and FRE in C](../tutorials/fre-c-start.md) | [Contexts, values and events](../tutorials/fre-c-api-context.md) |
| Project and display a scene | [Flash 3D](../tutorials/flash-3d-start.md) | [Geometry, Stage3D and host](../tutorials/flash-3d-api-camera.md) |

**Files → 3D viewer** opens the [model workshop](../tutorials/viewer-3d.md). Load GLB, OBJ, PLY, STL or SMD from disk. Try Shift+wheel on woman.smd and drag a wrist. LMB orbits, MMB pans and the wheel zooms. Open models from the installed `models/` directory or `ide/as3/models/` in a checkout. Solid faces use [runtime renderer selection](../../flashVM/doc/STAGE3D_RUNTIME_RENDERERS.md) and D24. Graphics draws edges and bones.


## Desktop tools

In Watch, choose **Pins → Paste expression** to track up to eight numeric
expressions per frame. Paste the same expression again to remove it. On a
new stop the previous result appears beside the current value. For example,
`items[55] + items[47]` requests missing array pages through the current
debugger. Each reply must match the paused task and cursor. The inspector
keeps at most 512 fields. A question mark indicates unavailable data or
an invalid expression. **Object links** traverses the loaded graph.
In **Debug Movie → Watch**, Ctrl+V adds the clipboard expression as a
draggable card. The card shows the current and previous results and
highlights a changed result. Right-click it to copy either result or
remove the expression. Calculations use copied fields from the stopped
movie.

`DesktopView.as3` draws the shell and both rails in SWF 9.
`ToolbarButton.as3` draws and highlights the **Files**, **Build** and
**Help** buttons. Click to open or switch a menu. Click the selected
button again or click the desktop background to dismiss it. The labels use
the font in the DesktopIDE assets. F10 opens or closes **Files**. In an open
menu, Up and Down cycle through available commands, Enter or Space runs the
highlighted command and Escape closes the menu.

**Help → Help** on the right shelf, the welcome Help button and F1 open
the installed bilingual global index directly in the existing reader
(with search, links, and examples). **Tutorials** remains the course list.

An idle desktop does not request crash files or DisVM input periodically.
On Linux, report publication wakes the player through the existing owner
notification lane; the first owner turn still reads saved reports. Without
an OS directory watch, reports are checked on existing owner activity only.
The DisVM input reader signals admission, records and retirement through the
same lane. Active media, animation, and actual deadlines retain their clocks.


The **Scene**, movie preview, output, Watch, compiled source, tutorials,
breakpoint condition, crash report and crash source occupy the shared
desktop. Drag a title to move its window or click the dash to minimize it.
Select its card on the left shelf to restore the window. Visible windows
also appear on the minimap and follow desktop pan and zoom.
[Window host](AuxiliaryWindow.as3) · [Desktop layout](WorkspaceLayout.as3)

AS3 draws the brush preview locally and fits the committed outline in a
detached `asinc` task. It sends the finished path to the document owner
for one Undo entry. Paint operations that depend on the other shapes on the
layer still use the document worker for clipping and merging. StyxRPC
messages and credits wake the desktop on arrival. Local worker queues
signal when data or space becomes available.
[Brush outline](BrushOutline.as3) · [Document paint](../dis/bridge/idevectormergedrawing.b)

Open **Files** at the top of the right shelf. The first two rows open a file
or create a Limbo, AS1, AS2, AS3 or SVG document. The next rows provide
Save, Save As, Undo, Redo, Close and Quit. **R1–R4** open the recent documents
listed below the grid. Empty slots are dimmed and skipped during keyboard
navigation. Each popup points to its shelf button. Choose **Back** to return
from a nested menu.

**Save** and **Save As** write the focused source through Limbo. **Save As** opens
the path dialog with the current path filled in. AS3 submits commands
with the committed view ticket through the existing channel. The file path
dialog appears when Limbo publishes the request, and accepts a path or
cancellation. AS3 draws ordinary opened panes from the committed snapshot. Click a
pane to raise it on press. Drag its title bar to move it, or drag the
bottom-right corner to resize it. During a title drag, FlashVM composes
the moving pane from the retained native layers used by the AS2 desktop. Double-click the title or click its square to maximize
the pane or restore its previous size. Click the dash or drag the title to
the left until its right edge is within 20 pixels of the shelf to dock it
at its original position. Drag a card along the left shelf to reorder it, or onto the table to restore
its window. Escape cancels a held reorder. The left shelf shows the workspace documents
in Limbo's order. Source, terminal and SVG cards show a small copy of the
displayed pane. The copy follows text, terminal output, accepted SVG geometry
and window size. The last visible copy is retained when the pane is docked. Selecting a
card activates its document, restores it if docked, or selects its MDI tab.
Limbo confirms these changes in a desktop snapshot. The **Scene** window
shares the table's pan and zoom. Minimize it from its title bar and bring
it back with its own left-shelf card. The minimap shows it while visible.
Drag empty table space to pan the windows together. Escape cancels the drag
and release commits the camera position. Roll the mouse wheel over the table
background or a window frame to scroll
the table. Hold Ctrl and roll the wheel over the empty table to zoom the
workspace, or over the title of an ordinary window to zoom that window.
Pinch with two contacts to zoom from the same surfaces on a touch device.
The installed SDL replay checks both directions over the AS3 window title,
including cancellation of an initial one-finger drag. It compares the
enlarged window with the Ctrl+wheel result and checks the original position
and size after shrinking.

Use the seven-page map at the bottom of the right rail to jump to a location
or drag the yellow outline. Both rails stay fixed. A background drag starts
after four pixels of travel. Inside FlashVM the [camera](WorkspaceLayout.as3)
shifts cached pixels and paints exposed strips with the
[shared AS2 and AS3 renderer](../../flashVM/src/styxrpc/player_view_camera.inc).
After 90 ms of wheel inactivity, the view sends one absolute position and
the scene ticket to Dis. Further scrolling can proceed during the round trip.
New geometry or an incomplete cache may require another scene capture.
The [Linux replay](../tests/check_as3_desktop_camera.py) checks motion with Dis
paused and navigation via the map. Run
`python3 ide/tests/check_as3_desktop_camera.py out` after installing the VMs and IDE.


From a source field, Ctrl+G joins its document to the MDI group for its source
family. Drag the group title to move it and use the bottom-right grip to
resize the container. The square maximizes the group or restores its previous
rectangle. Click a tab to switch documents. Ctrl+D in the active source field
detaches it into an ordinary window. Both presentations of a source retain
the same document and buffer worker. Click the source field
to edit. Each open source owns a resident AS3 worker and keeps its field
through layout updates. The worker checks the generation and revision as it
loads or writes a buffer through the editor channel. Commands flush edited
buffers before Limbo handles the action. Limbo asks for confirmation before
closing a dirty source or quitting. Ctrl+O opens, Ctrl+S saves, Ctrl+Shift+S
saves as, and Ctrl+W closes the active document. Ctrl+Z undoes an accepted buffer change
and Ctrl+Y or Ctrl+Shift+Z redoes it. If needed, the command sends the current
draft first, making that change one step in Limbo's history.
Use Ctrl+C, Ctrl+X and Ctrl+V in a focused source field to copy, cut and paste
through the system clipboard. Paste normalizes line endings to LF and leaves
the selection unchanged when the system clipboard is empty.
Ctrl+F finds the next exact match, wrapping at the end of the source.
Ctrl+H opens the replacement prompts. Enter the text to find, then enter the
replacement to change all matches in the current document. An empty
replacement deletes the matches. Escape dismisses the prompt. Limbo searches
the current draft and returns the selected range or the updated editor buffer.

Up and Down keep the preferred column across short lines. Home and End go to
the ends of a line. Ctrl+Home and Ctrl+End go to the ends of the file. Hold
Shift to extend the selection. Tab inserts spaces to the next four-column
stop. Tab and Shift+Tab indent or outdent selected lines. Enter carries the
leading indentation to the next line, expanding tabs to spaces.

Trackpad motion over an editor scrolls the text on both axes. Shift converts
vertical wheel motion to horizontal scrolling. The editor accumulates
fractional input and combines consecutive samples at the same pointer
position. It keeps the line gutter and scrollbars in sync and updates the
body of the retained window or tab group. The SDL replay checks fractional
vertical, horizontal and diagonal scrolling, as well as Shift-wheel and
scrollbar capture, with Dis paused.

Switching between open project tabs keeps their available drafts in the
editor. A repeated selection can reuse the pane's completed bitmap when its
detached paint inputs match. Fresh content is rasterized in that pane, and
the project rows stay visible. [Tab switch measurements](MEASURE.md#complete-source-tab-bitmaps)

The **…** menu at the left of a source tab group offers **Close**,
**Close Others** and **Reopen Last Closed**. **Close Others** keeps the
selected tab and asks for confirmation on unsaved tabs. Cancel stops the
remaining closes. **Reopen Last Closed** opens the most recently closed
file in the group that is still closed, using the contents on disk.

The arrow on the right of a source tab group lists recent files in viewing
order. Select a row marked + to reopen a closed file from disk. To browse a
compiled AS3 project, open **Project**
on the right shelf. **Files** lists the compiler-selected sources. **Tags**
indexes declarations in those files. **Find** finds matching lines,
including unsaved text from open editors. Press Enter to apply the query.
Use Up or Down to focus and browse results, then Enter to open the focused
file at the matching line. Escape returns to the query.
**Edits** lists live changes and retains recently saved lines after a project
file closes during the same IDE session. Discarding a draft removes its
unsaved rows and leaves earlier saves available. Select a row to open the
file at that line. Use the wheel to scroll the list.

Each editor compares its draft with the opened and saved text on a separate
worker. The gutter and project shelf accept line marks for the current
draft and save only. Further input updates the editor while that comparison runs.

ActionScript immediately selects an ordinary source tab in the current group
and focuses its local draft. A file still loading gains focus when its text
arrives. The document service receives the selected slot separately for legacy
commands. The first tab paint uses the retained editor and omits the thumbnail
draw. Source cards keep their last thumbnail captured when explicitly docked.
SVG-bound tabs still follow their scene binding through the document service.

In the paired SDL desktop, input that publishes a new scene can replace an
older detached raster request. Two background workers let a replacement
start while the old worker is still running. SDL takes only the latest
eligible result. Camera, ink and pane updates that depend on the displayed
recording keep their ordering. With `FVM_PAIRED_FRAME_TIMING=1`, trace
`FVM_PAIRED_RASTER_REPLACED` reports the superseded and replacement scene
revisions. See [the paired raster scheduler](../../flashVM/src/styxrpc/player_view_raster_schedule.inc).

Once SDL displays the current desktop, an isolated editor update such as
syntax highlighting or completion can redraw just that pane. Further
updates to the same pane coalesce while a patch is running. The worker
composes the affected rectangle from the saved layers. The project rows
keep their cached pixels and visual revision. With frame timing enabled,
`FVM_PAIRED_EDITOR_PATCH` identifies a pane shown by this path.

When switching tabs in the foremost source group, the editor is published
from its retained window tile. The same group keeps its map tile and the
project list stays on screen. The left shelf's card highlights are rasterized
on a separate worker, with only the latest pending selection kept. SDL
adopts the shelf strip after higher-priority editor work. Timing traces label
these presentations `FVM_PAIRED_TAB_EDITOR` and `FVM_PAIRED_TAB_SHELF`.
In that group a sibling tab handles its own pointer press. Selection still
occurs on click, and dragging ordinary window titles keeps its usual path.

The source editor colors Limbo and ActionScript with the toolchain's generated
scanners. Each editor slot has an independent background analysis port for
copied drafts. A scan still running for one tab can finish while another tab
displays or submits its own scan. The editor can save or close while the
worker scans. A reply is applied only to the matching draft.
The completion list opens by the caret as you type, including a single
candidate such as `this` in an AS2 script. Ctrl+Space also opens it. Use Up,
Down, Page Up, Page Down or the wheel to browse. Choose a visible row with
Enter, Tab or a click. Escape or moving the caret closes the list.
Completion offers local names and qualified API members
such as `Array.push`. The **Tags**, **API** and **Ext.** tabs have expand and
collapse controls. The API and extension tabs can filter functions, types and
constants. Double-click a declaration to insert its qualified name at the caret
or replace the source selection. Right-click for its reference or choose
**Tutorial** to jump to the selected symbol's example. Open general lessons
from **Help → Tutorials**. The light reader opens English and Russian Markdown from the installed
ZIP volumes, shows their SVG illustrations and follows links to other bundled
articles.
**Search AS3** looks through the selected language across API reference,
implementation guides, and lessons. Exact API names appear before matches in
signatures or article text. Opening a result reveals the first visible match.
**Run example** opens the installed example in Test Movie, with trace in
**Output**. Ctrl+C copies the selection or the whole log. The examples cover
Array, ByteArray, Graphics, Timer, event dispatch, the MovieClip timeline,
and TextField. **Open example in editor** opens the exact source from the ZIP
in a new unsaved AS3 window. In the Array.sort example, remove
`| Array.DESCENDING`, then choose **Build → Run**. The output changes
from `20,10,3` to `3,10,20`. You can still run the original from the article.

Both the [AS2 presentation](../as2/) and AS3 use `desktop-paired.dis`.

The source editor has a vertical scrollbar on the right and a horizontal
scrollbar below the text. Use the wheel over the text for vertical scrolling,
or Shift+wheel for horizontal scrolling. The wheel also scrolls horizontally
over the bottom track. Click a track or drag its thumb to reach a position.
Escape restores the position at the start of the drag.

### Navigate an open draft

In a Limbo or ActionScript editor, place the caret on a name. On the right
shelf, select **Symbols → Go to declaration**. **Next use** and **Previous
use** cycle through matching names in that draft. You can also step through
all declarations or functions in either direction. **Return to position**
restores a previous selection and vertical scroll position. Editing the
draft clears the history of up to 64 jumps. The same menu is available in
the object script editor.

The AS1, AS2, AS3 and Limbo editors open a left shelf with **Tags**, **API**
and **Extensions** tabs. Search for declarations by name or filter tags
to functions, types or values. Selecting a tag takes you to the
declaration. Selecting a catalog entry shows its signature for the
editor's language. The wheel and page arrows scroll the list. Enter in
the filter chooses the first result. Escape closes the shelf and
**Symbols → File outline** reopens it. **Return to position** also applies
to outline jumps.

A local FlashVM worker indexes the draft on the first jump or outline query.
Both use the same index until the text changes. The status line shows the match number and line, or a reason
when navigation is unavailable. The search is lexical and file-local.
It skips comments and quoted literals. Names in distinct scopes can match,
and declarations from imported files are outside this index. The editor
refreshes visible results after a draft edit. A stale row cannot select text
in a newer draft. Opening the dock and following a declaration work while
Dis is paused. See the [SDL replay](../tests/check_as3_desktop_camera.py)
with `--scenario outline`.

The native window close button uses the same workspace shutdown as
**Files → Quit**. An open file dialog is cancelled first. Unsaved source
is synchronized and prompts for confirmation before its editor retires.

**Build → Compile** checks the live source. **Build → Build** links the project
using unsaved named dependencies. **Error** returns to the diagnostic range in
the matching editor revision, and **Log** shows the compiler report. F7 builds
and F8 opens the diagnostic. The **Help** command reveals the Limbo help pane.

**Help → Tutorials** and the startup **Tutorials** button open the lessons
from the installed help volumes. Choose a section and lesson, use **EN** or
**RU** to switch language, and use **<** and **>** to browse the list or page
through the text. The reader draws the bundled SVG diagram next to the lesson.
Ctrl+C copies the current lesson and Escape closes the reader. The workspace
stores the selected tutorial language in `/.flashvm-as3-language` and restores
it on the next launch.

**Build → Run** starts the current Limbo buffer in a run console.
**Build → Term** opens the Inferno shell. Enter submits a line and Ctrl+D on
an empty line sends EOF. The terminal owner sends output and reports whether
input is still open. Closing the terminal retires its session.
Use the wheel or the vertical scrollbar to read earlier output. When new
output arrives, the terminal follows it if the view was at the end. When
you scroll up, it keeps the current top row within the retained transcript.

**Run** on an ActionScript source compiles a SWF and opens **Test Movie**.
An isolated guest thread owns the movie VM. The AS3 desktop receives copied
frames and trace output, translates pointer coordinates, and joins the guest
when you close the preview. [Preview binding](../../flashVM/include/flashvm/movie_preview.h)

Inside Test Movie, solid vector artwork is rasterized into transparent layers
and composited in display order. Moving and rotating a clip reuse the same
bitmap. Scaling and shearing use the cached image during movement and refresh
its resolution after the transform settles. Downscaling uses prefiltered
bitmap levels. Edits to geometry or color invalidate the affected layer.
While the movie runs, the SDL queue combines consecutive unpressed pointer moves before delivery.

When a running Test Movie changes its image or appends trace text, the
desktop repaints the affected Movie Preview and Output panes in their
existing positions in the window stack. An image and trace from the same
snapshot can queue both updates in one turn. The desktop reuses the cached
layers behind and in front of each pane. Opens and layout changes use the
regular desktop redraw. Shelf thumbnails are refreshed with that redraw
and before minimizing their panes.

Start a debugger to show an extra column on the right shelf. Open
**Watch**, select a row with **Up** or **Down**, then choose **Open** to
inspect a child or **Next page** to read more values. **Parent** goes up
one level. **Caller** and **Callee** change frames. For a writable scalar,
choose **Edit value**, enter a replacement, then **Apply** or **Cancel**.
A refused write selects the draft for correction. The attached FlashVM
inspector is read-only. Choose **Source** to browse the embedded files.
**Detach** leaves the external target alive. In Debug Movie, **Locals**
returns from Watch to the stack and breakpoint controls. The [XML files](shelf)
use the desktop language. The main shelf flyout takes precedence while open.

In each Watch, use the **Value** menu for the selected row.
Ctrl+0 restores the original display. Ctrl+1, Ctrl+2 and Ctrl+3 choose
decimal, hexadecimal and binary. For strings, Ctrl+4 displays Latin-1
and Ctrl+5 displays the copied bytes in hex. Ctrl+Shift+C copies the value.
Ctrl+Shift+X copies its path. Named paths keep their formats across
stops in the same frame and task. Anonymous rows keep them only until
the next snapshot. Edits always start with the original value.

Use **Pins → Pin / unpin** (Ctrl+6) on a named row. Watch resolves up
to 16 paths against the current frame at each displayed stop. A missing
field shows `?`. Load the required object page to resolve it. **Follow
next pin** (Ctrl+7) opens the next available path in this frame. **Copy
previous** (Ctrl+X) copies the previous observed scalar of the selected
pin. **Clear all pins** (Ctrl+8) removes pins in all frames. Detach or
changing tasks discards retained copies. Pins do not evaluate expressions.

In a local Dis session or an attached FlashVM, select a source line
and use **If…** (Ctrl+F9). Enter a single line of up to 256 UTF-8 bytes,
then use **Apply** or **Cancel**. An empty field sets a plain breakpoint.
The attached debugger also accepts this command in its source archive.

In the local Debug Movie stack, enter a line and select **If…** or
Ctrl+F9. Enter the condition and choose **Apply**. An empty condition
sets an ordinary breakpoint. Rebuild preserves the accepted condition
when the breakpoint can be mapped to the replacement SWF.

With a Limbo source active, **Build → Debug** or F5 builds the live
source and stops an IDE-owned Dis task at entry. The header shows the selected
task and instruction. F5 continues, F6 pauses, F11 steps into the next source
location and Shift+F11 steps over a call. F9 and Shift+F9 set or clear a
breakpoint at the caret in a named source. Ctrl+F11 opens the Watch summary.
Ctrl+F12 opens the retained Dis frame. Use Up and Down to select a value,
Left and Right to navigate copied fields, and Ctrl+Up or Ctrl+Down to change
frames. Inside a named array, Page Down fetches the next slice at the same
stop. The debugger refreshes the requested slices at the next stop in the
same frame. Ctrl+C copies the displayed rows. F2 edits a named scalar.
Enter or F7 sends the change with the
original value and stop, and Escape discards the draft. Shift+F5 stops
the task. Ctrl+Shift+F5 rebuilds and restarts it. The local Watch also has
**Stop** and **Restart** buttons. A command selected while reading a page
or writing a value runs after the Watch reply and the completed layout.

**Build → Profile** opens the live execution report. **Build → StyxRPC**
opens the transport report. Choose the same command again to refresh its
window. Ctrl+C copies the current report when that pane is active.

Run and Debug launched from an open source editor flush its draft and address
the editor by slot and generation. The document service checks that the
editor still exists before taking the build snapshot.
With an ActionScript source active, **Build → Debug** or F5 builds the SWF
and opens **Debug Movie**. The guest pauses at its first mapped source
location. The header shows the current line and stop ID. With the guest window
focused, use F11 to step, Shift+F11 to step over, F5 to continue and F6 to
pause. Escape or Shift+F5 closes the window and joins the guest thread even
while it is stopped. The transcript shows trace output and the guest's
reported failure when execution ends. A retained stop shows the copied call
stack and the selected frame's local values. Use Up and Down to change the
frame and Ctrl+F11 to show or hide the inspector. Ctrl+T and Ctrl+Shift+T
switch between the timeline and its workers. The header shows the selected
task. Pause, continue, and Watch follow that task. Ctrl+F12 toggles Locals and Fields.
Movie Watch and the debugger controls stay available during Continue.
The debugger indexes compiled source paths once per guest. It compares a
draft only with the units at its path, with a fallback for scene-owned script
aliases. Breakpoint and execution markers still require the matching source text.
Movie Watch has Locals, Links, Fields, Layers and Watch tabs. Layers lists
the authored layers captured for this debug launch, including MovieClips.
Links fits the incoming and outgoing references into Movie Watch. The tabs
and breakpoint row remain reachable while the graph is open. The **?** at
the top right of the debugger controls opens an SVG guide to the visible
buttons, including an open submenu. Scroll the guide for more descriptions,
press Ctrl+C to copy its SVG, or press Escape to close it.

In **Fields**, Up and Down select a value, Right expands it, Left returns to
its parent, and Page Down fetches another page from the stopped VM. Ctrl+Up
and Ctrl+Down switch frames. Ctrl+6 pins the selected path. You can also use
**Add to Watch** from the source context menu. In **Watch**, drag cards by
their titles and use the disclosure buttons to expand arrays and objects.
Double arrows identify shared objects. Directed arrows show field references.
Click the relationship caption to read the next one. Ctrl+C copies the
displayed values and named links. Watch keeps positions and open branches
and the first visible field on each card. At the next comparable stop,
Watch restores previously copied pages of expanded branches on demand.
A warm highlight marks a changed value or reference, or a new field in a
previously complete object. When both stops have a complete copy of the
same object, vanished fields appear as **[removed]** for one stop. A
removed scalar's context menu can copy its previous value. Missing fields
in a partial snapshot stay unconfirmed.

Expand objects by named fields and arrays by their indices. Positional
FlashVM tuples use the same Array representation. AS3 `Dictionary` entries
expose separate `key` and `value` rows, keeping numeric, string and object
keys distinct. Dictionary pairs are shown as copied data. A referenced object
can still be examined in the same card. Scalar cards use one value row.
Cards grow as their fields open. Directed links start at the visible field
or at the heading when that field is outside the card's current page.

Drag a card by its title to move it. Drag empty canvas space or use the
wheel to pan inside Watch. **Arrange** restores the grid, **−** and **+**
zoom around the viewport center, and **Fit** brings all cards and links into
view while keeping their positions. Each stack frame remembers its camera.
Choose **Find** or press Ctrl+F on the Watch tab to search the current copy
by field path or value. Up and Down select a result and Enter reveals it.
Watch opens an existing card's branch when possible and opens other results
in **Fields**. Escape closes the finder.

Right-click a card's title or one of its rows to open commands for that path.
You can pin a nested field as its own card, remove a pin, copy its exact path
or value, and change the format of a number or string. Object rows on a
stopped guest can open the reference graph or read another page of fields.
Choose **Edit value…** on a number, Boolean or string in a stopped local movie
timeline. F7 applies the change to that field and refreshes the expanded card.
Escape closes the context menu or discards the value draft.

F2 edits a selected number, Boolean or string in the stopped timeline.
F7 submits the value and Escape discards the draft. To set a breakpoint,
enter the line in the current source unit and press F9. Shift+F9 clears it.
Ctrl+G opens Movie Source and selects the stopped line in the exact compiled
source. The open window follows subsequent AS2 and AS3 stops without taking
keyboard focus from other windows. Use F5, F6, F11 and Shift+F11 in Movie Source
or choose the corresponding commands on its right shelf. If the current source
has an unapplied draft, the title follows the compiled stop and the draft keeps
its text and selection. Press F2 on the statement or function call, or open
the line number's context menu to toggle its breakpoint. The same controls
work in a matching open editor. The `>` in the gutter marks the next line.
F9 sets the point and Shift+F9 clears it in Movie Source. At a stop, right-click
a variable or property in the executing source and choose **Add to Watch**.
A red dot appears only after the guest accepts the point. The
status below the source reports lines with no mapped code. Apply draft changes
before setting or clearing points against the new build. The view supports the
desktop clipboard. For a build owned by the IDE, edit the snapshot and press
F7 to apply it through the
native compiler. A failed build keeps the draft and the stopped VM available.
A successful replacement stops at entry. Breakpoints in the same source
paths are restored at their original line numbers when those lines still
map to code. Debug drafts belong to the guest session. Apply leaves the
workspace file bytes on disk intact. Escape returns keyboard focus to the
movie. Press F5 to continue from the current stop.

**Build → Attach** connects to a separate FlashVM mounted by Limbo at
`/debug-target`. The workspace header shows the attached state and the
last stopped location. F5 starts or continues the target, F6 interrupts it,
and F11 steps from the current stop. Shift+F5 detaches and leaves the target
with its original owner. In an open matching ActionScript source, F9 and
Shift+F9 set or clear the line at the caret.
Ctrl+G opens the source archive published by the attached FlashVM and selects
the current breakpoint line when available. Ctrl+Page Up and Ctrl+Page Down
browse the embedded files, including files the target has yet to execute.
Ctrl+A and Ctrl+C select and copy text. F9 and Shift+F9 set or clear the line
at the start of the source selection and display the target's acknowledgement.
Escape closes the viewer. Ctrl+T and Ctrl+Shift+T select an attached FlashVM
task. Ctrl+F12 opens its Watch. Use Ctrl+Up and Ctrl+Down to change copied
frames, the arrows to browse fields, and Page Down to request further fields
of the same stopped object. Ctrl+C copies the displayed Watch.

### Drawing workspace

The left rail holds the drawing tools. The top strip shows brush diameter,
mode and tip, or object coordinates and node tools. The right edge has
separate fill and stroke chips, an RGB picker, and a column of quick swatches.
Click a chip to edit a color. Shift-click a quick swatch to apply it to the
stroke. The picker shows the hexadecimal RGB value and offers per-channel
sliders and one-unit buttons. A wide pane docks Geometry, Appearance and
Shape sections. **Scene** opens its floating animation controls.

Choose a round or square brush. **Normal** uses Merge Drawing on save.
**Fills** protects strokes and **Behind** protects existing fills and strokes.
**Inside** paints within the top fill at the first press and protects the
overlying artwork and the selected fill's stroke. A press on an empty part
of the page keeps the stroke outside the existing artwork. The live trace
and fitted outline use the same local masks. When saving SVG, the document
owner clips the vector paths and approximates curved stroke coverage with
vector sweeps. The SVG icon sheet is built into the movie by the project
toolchain.

To recolor a selection, pick a fill with the arrow, switch to the brush,
choose **Selection** and apply a fill swatch from the palette. The arrow's
selection stays active for the palette operation. A local draft changes
color immediately and records one Undo step.

### Brush and Selection

Brush previews reuse the paired desktop's pane damage and round stamp.
On release, a separate ActionScript worker smooths the sampled positions
and fits a closed outline. The window replaces the visible trace when the
worker result is ready. Selection, edits and Undo/Redo use this local
draft. Document operations such as Save publish its contours. Pen saves an
open stroke. Merge Drawing can combine compatible fills or split
intersecting colors into selectable regions. A difficult intersection may
leave a compound fill of overlapping rounded contours.
Dragging the middle of a segment with the Selection arrow bends it with
both endpoints fixed. Use Nodes to move anchors or individual handles.

With the Selection arrow, click an opaque fill or one outline segment.
Double-click a fill to select the entire figure, or double-click the stroke
to select its connected contour. Drag from an empty area to select pieces
of fills and strokes with a rectangle. Move, cut, copy, paste or delete
that selection. The swatches and Style panel apply to one selected piece. Press Delete or use **Edit → Delete Selection**. Selection
leaves the SVG untouched. Moving or deleting its pieces creates one Undo
entry. The marquee cuts strokes along their centerlines. Clipped curves
keep their original segment types. Raster images and partially enclosed
gradient or translucent paths stay outside the split.

### Shape and guide controls

In a flat SVG or an artwork draft, choose the arrow, select a path and open
**Shape** on the right. **X, Y, width, height** takes four integer SVG units,
such as `80,70,410,220`. The rectangle includes curve controls. A flat axis
must stay flat. Positions must stay within the pasteboard from −4000 to
5000 horizontally and −2400 to 3000 vertically.

For **Union**, **Subtract** or **Intersect**, enter additional filled path
numbers separated by commas. Count from 1 at the back. The backmost path
supplies paint, ID and position in the drawing order. Subtract removes all
other operands from it. An empty result removes the operands. One Undo
restores them. As in the AS2 editor, composition works on sampled segments.
The AS3 worker uses 16 steps per curve, up to 1024 input edges and 4096
split intervals. A refused operation leaves the originals intact.

**Shape → Place pivot** sets a crosshair on the next canvas drag. Drag the
crosshair in Select mode to move it. **Auto pivot** restores the outline
centre. **Guides** toggles rulers, guide and node snapping independently.
Drag from the top or left ruler to place a horizontal or vertical guide,
or hold the left button in their corner to move the origin. The crosshair
previews the snapped position while held and disappears on release. Use
**Guides** in the top properties bar to enter X for a vertical guide or Y
for a horizontal guide, measured from the ruler zero. Enter accepts the value.
Click **X ›** or **Y ›** to cycle through existing guides on that axis.
To remove a guide, choose **Remove nearest guide** and click near
it. Each window holds up to 64 guides per axis. The construction overlay
and rotation origin last for the window lifetime and stay out of saved SVG.

**Files → SVG** creates an empty vector document. **Files → Open** opens
an existing SVG in the same kind of window. The AS3 desktop
renders the straight, quadratic and cubic outlines supplied by Limbo.
Imported native SVG paint carries separate fill and stroke opacity, stroke
color and two-stop horizontal gradients. The paint survives Save As and
reopening the saved file.

Drag **Scene** by its title. The palette stays on screen as you pan the
desktop. Switch between **Layers**, **Timeline**, **Library** and **Movie**.
A flat SVG stays flat on open. **Create timeline** or the first layer
edit starts a 12-frame scene at 12 fps. Undo restores the original artwork.
Choose an unlocked, visible layer and a frame to draw rectangles, ellipses,
Pencil strokes, Brush strokes or Pen paths directly on the scene or MovieClip
canvas. The Brush paints a raster preview as you drag. A separate ActionScript
`asinc` task fits the contour on release, and the original frame and layer
receive one editable fill. Both tips work in **Normal**, **Fills**, and
**Behind**. **Fills** protects visible strokes while **Behind** protects visible
fills and strokes on this exposure. The ActionScript worker clips the finished
outline before it reaches the document owner. A fully protected drag creates
no key edit.

Drag a rectangle or ellipse between opposite corners. Finish a Pen path by
clicking its first anchor or using **Finish path**. Drag the Pencil to make an open path, or click to place
a round dot. It uses the stroke color and the width set with **−** and **+**.
Press Escape during a drag to discard the preview. Drawing on a held frame
updates the key that supplies it. Drawing between tween endpoints creates
a key at that frame with the sampled artwork.
Each finished figure is one Undo step. **Layers → Edit key artwork** still
opens a separate SVG editor with the full set of path tools. Use
**Key → Apply Artwork** in that editor to commit its changes.

The left column contains Select, Nodes, Brush, Pencil, Pen, Rectangle, Ellipse,
Polyline, Undo, Redo, width −/+, Fill and Finish. Drag between opposite
corners to draw a rectangle or ellipse. In Nodes mode, use the row above
the rulers to edit segments and tangents. Ctrl-click toggles an anchor.
Use the path icon below the swatches for a path with multiple anchors.
Click to add a corner or drag to set handles. Click the first point to
close or the check mark to finish an open path. The preview stays local
and a completed path creates one undo entry.

Select a path to see its **X/Y/W/H** in SVG coordinates. **Layers → Objects**
also offers relative movement, alignment, guide controls and opacity.
Choose additional filled paths for alignment as for boolean operations.
Click a swatch for the selected fill, Shift-click for the stroke and
Ctrl-click for the gradient endpoint. Ctrl-click the same endpoint again
to restore a solid fill. Use **Style** in **Objects**
to enter fill, stroke, width, fill opacity, stroke opacity and gradient
endpoint as comma-separated values. Colors use `#RRGGBB` or `-` for no
paint. Width is 1–32 with a stroke and 0 without it. Opacity is 0–100
percent. **Apply** records all six fields as one edit. Ctrl+C and Ctrl+X copy and cut the selected path to the IDE
session clipboard. Ctrl+V pastes a path with its appearance, replacing a
selected path or appending to the drawing. The document owner
applies editing gestures upon release. The AS3 desktop previews the
selected outline during a move, corner resize or rotation and shows a
provisional anchor while a node or handle is dragged. The preview uses
copied paths of up to 512 nodes.
Escape cancels the gesture.
Press Ctrl+Z or
Ctrl+Y to move through history, and use **Save** or **Save As** to write
the SVG. Reopening the file uses a new owner and renders the stored paths.
In a root vector scene, **Scene → Timeline** shows
the current frame, total frame count and label. The matrix in **Layers**
and **Timeline** lines up every layer against the same numbered exposures.
Click a cell to select its layer and frame together. A dark square marks an
explicit key, an amber square marks a Stop key, and the blue column marks
the current frame. The matrix arrows go to the first frame of the adjacent page.
Use the arrow buttons to
view adjacent exposures. Use **|<** or **>|** to jump to the first or last
frame. Ctrl-clicking an arrow has the same effect.
Use Play to advance held frames at the scene’s
frame rate and Pause to keep the current frame. Playback ends on the
last frame. Pressing Play there restarts from the first frame. **Onion**
shows changed paths and bitmaps over the current drawing. The previous
frame is tinted red and the next frame blue. Held artwork keeps its color.
The overlay hides during playback and returns when playback stops. If the
preview exceeds the delivery budget, only the current frame is shown.
**Layer** cycles through the root layers. **Hide** or **Show** changes the
selected layer on every frame. Ctrl+Z and Ctrl+Y traverse visibility edits.
Saving a changed scene writes its layer flags and rebuilds the frame-one
SVG cover. Playback, onion skin and layer selection leave the file bytes intact.

Use **Key** to copy the selected layer’s held drawing into a key at the
current frame. **Blank** clears or inserts a key and **Remove** restores
the preceding held drawing by deleting the current key. The first key
can be cleared. Locked layers keep their key contents. Key edits and
visibility edits share Ctrl+Z and Ctrl+Y history.

Shift-click a timeline arrow to move the selected key to an empty neighboring
frame. Ctrl+Shift-click copies the key. In either case the view follows
the destination. The first key, occupied frames and locked layers are protected. Frame labels and other layers keep their places.

Click a numbered cell to view a frame. Use **<<** and **>>** to page
through groups of 12 frames. To move a key, drag it to a free cell.
While dragging, enter a page arrow to change pages. Leave the arrow and
enter it again to turn another page. Press **Copy** before dragging or
hold Ctrl at the start of the gesture to make a copy. The first key can
be copied and must stay in place. Green marks a valid destination and red
marks a refused one. Escape restores the original page. A successful drop
selects the destination and adds one history edit.

In **Edit → Key options** on the right shelf, toggle motion tweening,
shape tweening or a stop for the selected key. Enabling a tween requires
a following key on the same layer. A move carries these settings, bitmap
and clip references, and the frame scripts to the destination. A script
in the same dialect on both frames blocks the move. Copy carries the
artwork and flags. Frame labels stay at their frame numbers. Open frame
and figure tabs follow their original targets through Undo and Redo.

Use **Frame** on the right shelf while editing a timeline. Opening a field
pauses playback. [**Frame label**](FRAME-LABEL.md) accepts a name unique to this timeline
(up to 64 characters). Start with an ASCII letter or underscore. Following
characters may also include digits, dots and hyphens. Clear the field and
click **Apply** to remove a label. [**Frame rate**](FRAME-RATE.md) sets 1–60 whole frames
per second on the root scene. Clips inherit this rate. [**Minimum frames**](FRAME-MINIMUM.md)
accepts 0–120. Set 0 for automatic length. For example, with a last key
at frame 8 and a label at frame 10, a minimum of 6 still plays 10 frames.

**Frame actions on the right shelf**

[Edit AS2](FRAME-EDIT.md) · [Load AS2](FRAME-LOAD.md) · [Save AS2](FRAME-SAVE.md) · [Clear AS2](FRAME-CLEAR.md) · [Apply and test](SCRIPT-TEST.md)

Use **Edit → Undo** or **Redo** for each change. In a clip, choose
**Clip → Apply Timeline**, return to the original scene and save its SVG.
If the parent changed, the draft stays separate to protect newer edits.

In **Scene → Layers**, select the layer whose vector fills define the mask and
click **Clip** on each target layer. The mask row and its targets carry different
badges. **Clear** on a target removes the link. Mask geometry follows the source
layer’s exposed keys. Links stay within one timeline, support Undo and Redo,
and round-trip in SVG. The SVG cover shows the masked first exposure.
This version clips solid vector fills. Target strokes, gradients, bitmaps,
chained masks and SWF export of masked scenes remain unsupported.

**Rename layer** accepts a unique name beginning with an ASCII letter
or underscore. The remaining characters can also include digits, dots
and hyphens, up to 64 characters total. **Delete layer** removes the
selected layer and its keys. An unlocked layer can be deleted when
another layer remains. Both operations are undoable.

**+Layer** inserts an empty layer after the selected one. **Up** paints the
layer later, in front of its neighbor, and **Down** paints it earlier.
**Lock** protects its keys. Use **Unlock** to edit them again. Layer order,
insertion and locking use the scene’s Undo and Redo history.

Scenes with shared vector definitions and held keys in nested MovieClips
can be scrubbed and played in the vector pane. A clip held by a one-frame
parent keeps its own clock. Motion tween sampling follows the shortest
rotation of matching named instances. Shape tween sampling interpolates
matching path commands directly. It resamples corresponding open or closed
subpaths by distance when their command types or counts differ. The current
shape holds until the next key if subpath counts or closure differ.
[Import an image](LIBRARY-IMPORT.md) from the workspace into the active scene.

[Place a library asset](LIBRARY-PLACE.md) on the current key from **Library**.

[Delete a MovieClip](LIBRARY-REMOVAL.md) after reviewing its placed instances.

[Update a MovieClip](LIBRARY-UPDATE.md) from the artwork on the selected layer.

For scenes with a library, edit contours through **Edit Key Artwork**.
Scenes with unsupported content show their embedded SVG cover.

**Test SWF** links the selected SVG scene and runs it in the existing isolated
Test Movie window. The same linker handles registered groups with an embedded
bitmap and vector artwork. A scene requiring bitmap playback can be tested
from its static cover. Escape closes the guest.

**Test AS3** runs the stored AS3 variants in a SWF 9 guest. Choose
**Movie → Export SWF 9 (AS3)…** on the right shelf to save the build to a
new file. The AS3 export preserves vector and bitmap geometry, attached
MovieClip scripts, timeline stop markers, and buttons that jump within
the current timeline or to a parent or root timeline.

Right-click the visible artwork and choose **Edit AS1**, **Edit AS2**, or
**Edit AS3**. On a MovieClip this opens its saved script. On an unlocked
vector contour it creates a MovieClip at that placement and opens its script.
For artwork inside a placed clip, the **Child AS1**, **Child AS2**, and
**Child AS3** commands target the nested timeline. Commands also appear under
**Edit → Scripts** on the right shelf after clicking the artwork.
Each script opens in its own editor. **Apply** checks the dialect and updates
the scene. **Scene** returns to the drawing. Save the SVG there to persist the
scripts. Both clip creation and script changes support scene Undo and Redo.

The right shelf reads [XML descriptors](shelf/) for the focused pane type.
Select the desktop background or **Desk** to show the desktop descriptor.
With the Select tool, double-click a placed MovieClip to edit it in place.
It opens at the visible exposure and keeps its placement on the canvas.
Artwork outside the active clip stays visible, muted and read-only.
Double-click a child to go deeper. **Back** in the Scene window returns one
level. Re-entering a definition brings its existing draft forward. Apply the
draft through the Clip or Key menu, then save the root SVG.
**Clips** on the right shelf opens the MovieClip catalog, including unplaced
definitions. Select a clip to open its timeline in a separate window. Select
an explicit key on an unlocked layer and choose **Edit → Edit Key Artwork**.
The artwork draft uses the regular SVG tools. **Key → Apply Artwork** updates
the key's paths and keeps placed instances. **Clip → Apply Timeline** updates
the original scene. Save the SVG from the original scene window. For a
static definition, choose **Preview** or **Edit Artwork** in its submenu.
**Key → Apply Artwork** updates that definition in the original scene.
In a nested timeline, placed PNG, JPEG and GIF images appear in their
paint order alongside the paths. Moving a key moves its image placements.
Editing the key artwork keeps those placements and the original embedded
file. Saving the scene preserves the embedded bytes for SWF export.

When a previous VM failure leaves a report, the paired AS3 desktop opens
**Crash Report**. **Previous** and **Next** browse the report. Click a frame
with a source location to open a read-only excerpt and select **Report** to
return. **Copy** copies the entire report from any page. **Close** records
that exact report as read.

**Tasks** lists current windows with their dimensions or docked state.
Selecting a row focuses or restores that window. In the descriptors, a
`menu` contains child rows and a `command` connects its label to an action
in [ShelfActions.as3](ShelfActions.as3). The desktop build bundles the
descriptors. Identical menu definitions keep the existing controls on
focus changes.

Use `row` to arrange up to four controls side by side on the shelf or in
a submenu. A `readout value="zoom"` cell displays the acknowledged scale.
The [desktop descriptor](shelf/desktop.xml) puts both scale buttons in
one row and has a separate readout.

On the desktop shelf, **View** fits a rectangle, resets the scale to 100%
or resets the viewport position. **Minimize all windows** docks the open
windows. **Restore all windows** brings them back at their previous
positions. Use **Cancel** or Escape to cancel an unfinished zoom rectangle.

Use **Desk → Setup → Theme** to choose Slate or Ink and
**Desk → Setup → Editor font size** to choose the default size or 12, 16,
or 20 px. The workspace stores both settings and restores them on launch.

**Desk → Setup → Interface language** switches the shell menus, the
welcome card, the right shelf, the canvas context menu and tutorials
between English and Russian. A shelf control can provide an optional
`label_ru` caption alongside its common `label`.

**New → Application** opens a runnable AS3 SWF 9 or Limbo program in an
editor. Use **Build → Run** on its shelf to run the draft and **File → Save As**
to choose a workspace path.

Use **Export SWF** on the timeline to save a new compressed SWF 8 with
the stock SWL linker. The export retains root labels, the frame rate, held
keys and named MovieClips with their independent timelines. The linker
writes motion as matrix updates and samples shape tweens into
vector contours. Authored AS2 frame scripts are compiled by the stock frame
compiler, and linked buttons keep their destinations. A compiler error stops
the export before opening a file. Existing files and source SVG bytes are preserved.

Build DisVM with the native compiler service. The build places
`desktop-as3-build.dis` beside `disvm`. The service compiles AS3 to ABC
through FIR and links the movie with SWL. The `DesktopView.swlp` plan
specifies one frame at 24 fps. SWL sets the stage to 1000 × 600.

The workspace build installs separate AS2 and AS3 presentations when the
DisVM native compiler is enabled. Both launchers use the same sibling
DisVM and FlashVM packages. Pass `--no-jit` to a launcher to select both
interpreters.

Menu **8** and `./8.sh` default to AS3. This also works with a standalone
`desktop-ide-as3` package containing the movie and Dis modules. Select **8a**
or run `./8.sh --as2` for AS2. The installed `run-desktop-ide.sh` accepts
`--as2`, `--as3` and `--assets DIRECTORY`. The last selection wins.
Compiler-free builds and standalone AS2 packages start AS2.

```sh
./build-workspace.sh --projects desktop-ide
as2="$PWD/out/desktop-ide"
as3="$PWD/out/desktop-ide-as3"
disvm="$PWD/out/disvm-runtime/disvm"
player="$PWD/out/flashvm/flashvm_styx_player"

"$as2/run-desktop-ide.sh"
"$as2/run-desktop-ide.sh" --as2
```

Use `run-desktop-ide.sh --local-pair` to start the installed player over an
inherited Unix socket pair. The same mode is available directly from DisVM.
From the project directory, set `assets` to `"$as3"` or `"$as2"`. Replace
`--jit` in both places with `--no-jit` to test the interpreters.

```sh
assets="$as3"
"$disvm" --styx-local-pair "$player" --jit --window -- \
    --at /rpc --assets "$assets" --document /example.b -- \
    --native-spawn --jit "$assets/desktop-paired.dis"
```

[Local pair CLI](../../disVM/runtime/TERMINAL-LAUNCH-CLI.md)

### Resizable learning reader and ordinary editor debug controls

In v0.2983, the shared Help/Tutorial reader has a bottom-right resize grip
and keeps its document/search when resizing or opening an editable example.
The active ordinary source pane exposes the same session's Run, Debug,
Pause, Continue, Into, Over, Stop and Watch commands as the scene debugger,
subject to the accepted source identity. See the [editor guide](../CODE-EDITOR.md).
