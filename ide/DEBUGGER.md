# Debug FlashVM and DisVM from the IDE

[Русский](DEBUGGER.ru.md) · [MDI/SDI](MDI-SDI.md)

Use **Scene → Movie → Debug** for a movie authored in Dis IDE. Use
**Debugger controls → Attach Flash** or **Debugger controls → Attach Dis** to attach to a separate VM. For an
attached target, **Debugger controls → Panels** opens the position, stack and Watch
windows. The IDE sends commands and receives copied snapshots through its
[typed debugger session](dis/bridge/idedebug.m).

The paired desktop's right-shelf **Debug** opens a movable **Debugger controls**
window. The shelf menu contains **Start**, **Stop** and **Restart**. Use the
floating window for **Pause**, **Continue**, stepping, breakpoints and
attachment. Drag its title to move it. **Stop** ends an IDE-owned debug run
or detaches an external target. **Restart** is for IDE-owned programs.

## Debug from an ordinary source tab

Open the AS1, AS2, AS3 or Limbo source in the paired desktop and select
**Debug → Start**. The ordinary editor and source opened from a scene share
the tab, source gutter and context menu. Right-click the gutter or press **F9** to
set or clear a point. At a stop, the gutter shows the current line in the
matching compiled source. Right-click a variable and choose **Add to Watch**.
The selection belongs to the displayed stop and frame. Edited text is kept
in its existing editor. The execution marker follows the compiled copy
until a new build is accepted. Open Limbo sources listed by one local debug
image can share a tab group, retaining each editor's draft and undo history.

### Steps.as3 walkthrough

1. Choose **Help → Tutorials → ActionScript 3 course** and open the lesson about functions, arrays and loops. Follow the `Steps.as3` link at the end and open the example in the editor. The draft can be debugged without saving. Ctrl+C on a single-file example page copies the source with its original line endings.
2. Click line number 16 in the AS editor or place the caret on that line and press **F9**. An outlined dot queues the point for the next launch of that exact text. Repeat to cancel. After changing code, set new points or undo the edit.
3. Press **F5** or **Debug**. The dot turns solid red after the VM accepts the point. You can also add and remove points during debugging. Movie Watch reports refusals for lines without executable code.
4. Return to the ordinary `Steps.as3` window. The arrow and yellow band mark line 12. Three presses of **F11** move through 13, 14 and 15. **F5** continues to 16. **Shift+F11** steps over a call. **Shift+F5** stops debugging.
5. In [Steps.as3](as3/course/Steps.as3) set a breakpoint on the condition at line 26. With `done = 2` and `total = 3`, one source step goes straight to the division on line 29. Only `total <= 0` reaches `return 0` on line 27. To try that path, pass 0 as the second argument and start a fresh debug run.

The editor scrolls once per new stop, keeping the caret and selection intact. Draft binding uses the launching slot and logical path, the admitted window generation and the exact compiled source. Changed text requires a fresh build. Queued points live in the window until submitted and are never written to disk.

[SDL lesson and saved file check](tests/check_as3_script_debug.py) exercises both VMs with and without JIT. For static SDL, link the test player with the [driver](tests/paired-sdl-as3-course-links.c), `-DFVM_SDL_WRAP` and `-Wl,--wrap=SDL_RenderPresent`. Pass `--disvm`, `--player` and `--assets` pointing to the installed AS3 desktop with its help volumes.

**Test Movie** and **Debug Movie** each run their SWF timeline and raster on
a separate native guest thread with the SWF's frame rate. The debugger UI
uses copied stop data and polls Watch and breakpoint replies from the guest.
When input or repaint delays the IDE, it can present the newest completed
guest frame on its next turn. SDL presentation stays on the display owner.
Closing a guest requests cancellation. A runtime thread joins the completed
guest after it releases its own VM.

[Guest clock test](../flashVM/tests/movie_preview_clock.cpp) ·
[Launch replay](tests/check_as3_movie_launch.py) ·
[Limbo Watch replay](tests/check_as3_desktop_dis_debug.py)

Since v0.2983 the active ordinary editor also has direct Run/Debug and
session buttons (Pause, Continue, Into, Over, Stop, Watch). The installed
desktop package check exercises the footer through native SDL clicks:
`check_as3_movie_launch.py --editor-debug-bar` replays two Debug launches,
breakpoint set/clear and stepping for each AS1/AS2/AS3 profile in both modes;
`check_as3_desktop_dis_debug.py --editor-debug-bar` starts, steps, opens Watch
and stops a real local Limbo task. These are additions to the keyboard tests.

### MovieClip motion between frames

Test Movie and a running, unfocused Debug Movie can show up to 60
presentation samples per second. Consecutive authored poses with compatible
cached artwork interpolate position, rotation along the shortest arc, scale
and shear. At the next timeline deadline the viewer presents the exact
target. Script reads see the assigned values immediately. Between authored
turns the renderer composites retained pixels without calling getters,
dispatching events, advancing the playhead or polling timers.

The renderer presents the authored raster when the painter order, paint or
background changes, or a scene uses an unsupported paint path such as text,
a mask or a filter. A debugger stop and a selected or isolated scene show
the exact captured image. [Renderer check](../flashVM/tests/movie_preview_layers.cpp)
covers intermediate pixels, painter order, targets seen by scripts and
the fallback on a drawing edit.

## Debug a movie in the graphics editor

1. Open a scene and choose **Scene → Movie → Edit AS2** to enter the frame
   script. Select **Accept** to store it in the scene. You can also edit a
   MovieClip's script and test the MovieClip from the library.
2. Choose **Scene → Movie → Debug** or use **F5** with the graphics editor
   active. The IDE opens **Debug Movie** and stops before the first executable
   statement. **Movie Watch → Source** opens the compiled script at the arrow.
3. Put the caret on an executable line and press **F9** to toggle a point.
   A hollow marker is pending. A filled marker means FlashVM confirmed it.
   Watch reports lines without executable actions. Line points belong to the
   currently open scene, with separate sets for Stage and each MovieClip frame.

| Command | Shortcut | At a stop |
| --- | --- | --- |
| Continue | **F5** | Run until the next breakpoint or pause. |
| Step over | **F10** | Move to the next statement in the current frame. An explicit point in a called function still stops. |
| Step in | **F11** | Move to the next statement, entering a call when it begins. |
| Step out | **Shift+F11** | Return to the caller. At the outermost frame, continue the movie. |
| Stop | **Shift+F5** | End the debug movie and close its Watch and source windows. |

**Pause** requests a stop at the next AVM1 action. **Stack** shows the
active frames and the engine of each frame. Use **Tree** for locals, arguments
and the active display object's own values under `target`. Select a named
local to enable **Definition** and **Next use**. These commands use the compiled
snapshot and the declaration's lexical scope. Use **Output** to see `trace()`.
The preview shows the last completed frame while the guest is stopped.

The local debugger uses the regular FlashVM in a separate thread. The IDE
compiles the accepted source. The Limbo scene service passes the frozen plan
and source manifest to SWL. SWL produces the FWS and its matching SWD together.
ActionScript selects the target and the step mode, tracks stop IDs, and
displays the snapshots copied by the native FlashVM owner.

The local movie debugger uses an in-process mailbox between the ActionScript
owner and the guest thread. The SDL player exposes it through
`HostInput.openMovieDebug` even with `FVM_ENABLE_STYXRPC=OFF`. The paired IDE
uses the same guest through `hostInput.openMovieDebug`. StyxRPC carries the
commands and snapshots for a separate, attached FlashVM target.

The local debugger's copied stop, raster, Watch reply, point and edit
acknowledgment, asset request and worker changes publish a native terminal
wake. The AS2 and AS3 paired owners consume these copies on actual owner
turns rather than periodic status requests. An explicit rebuild or Watch
request can still have a one-shot timeout; a running movie has its authored
frame clock. Closing the guest uninstalls its wake callback before shutdown.
The [local movie](../flashVM/tests/movie_preview_clock.cpp) and
[worker](../flashVM/tests/debug_worker_events.cpp) event regressions exercise
this path in interpreter and JIT modes.

SWD maps frame Actions compiled to AVM1, including named MovieClip scopes.
AS3 builds supply their own source index. Use the attached player to debug an
existing SWF with an external SWD or to control `asinc` workers independently.

### Browse live MovieClip instances

The **MovieClip** tree in **Debug Movie** lists live instances under Stage.
Expand a branch to see its children. A row starts with a unique live instance
number and, when available, the project library name or SWF linkage name. For
an unnamed SWF definition the tree can show `SWF #` and its character ID. The
instance name, origin, frame counter and depth appear below. Names such as
`instance1` can repeat in different parent timelines.

**Graphics** marks a sprite assembled by the IDE for a group or to preserve
a shape's registration point. These sprites account for extra levels under
authored clips. A single library MovieClip can also have several placements,
each with its own live instance number.
Graphics rows are hidden by default. MovieClips inside them appear under the
nearest visible parent. Turn on **Show graphics** to see the full hierarchy.

Click a row to outline the instance in the last rendered frame. Double-click
a row to isolate the clip and its descendants and open the mapped script for its
current frame. The isolated clip becomes the preview root. Its own position,
scale, rotation, alpha and effects apply to its descendants without inheriting
the original ancestors' transforms. While paused, double-click a painted clip on the preview to enter
the deepest painted instance at that position. Use **‹** and **›** for clip
history or **Stage** to restore the full view. Continue and Step still operate on
the same timeline and call stack. The viewport uses the last rendered pixel
positions, so an instance without visible paint can appear in the tree before
it can be outlined.

For `loadMovie` and `MovieClipLoader.loadClip` in a Debug Movie guest, the IDE reads the requested SWF through
the workspace VFS. Relative paths in a loaded movie resolve from that movie's
directory. The IDE also reads a neighboring file with the same basename and
a `.swd` extension when present. Its matching sources are added to the same tab
stack. A loaded SWF without a matching sidecar still appears in the tree. The
local tree is available in **Debug Movie**. MovieClipLoader delivers start,
progress, completion and initialization through the usual listeners. A missing
SWF delivers `onLoadError`. `unloadClip` clears the target at the next turn of
the guest's resource queue.

For a separate FlashVM, select **Debugger controls → Attach Flash**, open **Debugger controls → Panels**,
and select **Clips**. **Attached Movie** shows the target's copied stage with
the same selection, double-click and history controls. A focused clip's source
opens in the attached debugger's existing tabs. The preview toolbar has **Pause**, **Continue**,
**Step in**, **Step over**, **Step out** and **Watch**. From the preview or a Flash source tab,
**F5** continues, **F10** steps over, **F11** steps in and **Shift+F11** steps out.
Step out resumes execution when there is no caller. On pause, browsing uses the latest completed frame and the
live tree at the current stop. The attached preview subscribes on a separate
`.debug-movie-events` fid. Frame captures, stop/resume and scene changes wake
that subscription; the ordinary Watch does not receive frame notifications.
Closing the preview cancels its pending read. Snapshot reads coalesce while
one is outstanding; there is no timed polling or legacy fallback. It limits the longest bitmap side to 512 pixels.

In the clip shelf, **Frames** lists the viewed clip's labeled frames, mapped
scripts and authored placement handlers. Select a row to open its source
without advancing the playhead. **Depths** shows occupied SWF display depths
at the sampled frame, including placed artwork. Plain SWF export can omit
the authoring tool's layer names.

### Source and watched values

At each mapped stop, the IDE opens the source and shows the stopped line.
Visited files stay in named tabs. Use **←** and **→** to go back and forward
through visits, restoring the caret and scroll position. The execution arrow
belongs to the current stop even while another tab is open. The **Source**
button in Watch returns to the stopped location.

The source reader keeps the **Tags** outline. Click a line number to toggle a breakpoint. A hollow dot is awaiting the
VM's acknowledgement and a solid dot is enabled. The arrow shows the
current stop. **Ctrl+Page Up** and **Ctrl+Page Down** switch between source tabs.
In Flash source, **F9** toggles the point at the caret. You can also click the
gutter or choose **Toggle breakpoint** from the line's context menu.

Hover over a variable to see its copied value at the current stop. **Ctrl-click**
opens the nearest declaration or built-in help. Right-click a variable and
choose **Add to Watch** to keep it visible across steps. A right-click on a
symbol without a captured value opens its declaration or help directly.

In a bound source editor, right-click an identifier or dotted path and choose
**Add to Watch**. The resulting card follows the corresponding compiled source.
Two clips can watch the same name independently. When execution pauses in
another source, the card shows that its current value is out of scope.

Open **Breakpoints** at the bottom of Movie Watch to browse acknowledged
points. Select a row to open its compiled file and line in Movie Source.

Expand an object or array in **Tree** or **Watch**. Right-click a child row to
watch that field as a separate entry, change its display format, or open
**Links** for a reference. Numbers support decimal, hex and binary
representations. Strings support UTF-8, Latin-1 and hex byte previews. The
highlight marks the value that changed since the latest comparable stop.
Object links show incoming and outgoing aliases in the copied graph. While
the target runs, **Watch** keeps the last sample. Values outside the current
scope are unavailable. The VM's bounded snapshot can omit some fields or string bytes.

A Watch card with more than ten copied child rows has paging controls.
**Not captured** distinguishes a pinned field missing from an incomplete
copy from a field that is currently unavailable. A missing field is marked
as removed only when comparable snapshots both enumerate its parent.

### Scripts and conditional breakpoints

Debug adds each script from the compiled scene or the attached SWF's SWD to
the source tabs. Open any tab before Continue and click an executable line in
the gutter. Attached tabs can read the original text directly from SWD.
For a local AS2 movie without SWD, **Debug → Start** stops at the first AVM1
action. Use **Continue** or step through the actions.
[Scripted movie launch check](tests/check_movie_debug_start.py)

Right-click a source line and choose **Breakpoint condition…**. Enter a
condition and press **Apply**. A diamond marks the conditional point. Applying
an empty field changes it to an ordinary point. A rejected condition keeps the
previous point. Continue evaluates the condition at the line. Step and Pause
can still stop independently.

Use names, named data properties and array indices, with numbers, strings,
Booleans, `null` or `undefined`. Use `==`, `!=`, `<`, `<=`, `>`, `>=`,
and combine tests using `!`, `&&`, `||` and parentheses. Comparisons use
the existing types. Ordering comparisons require numbers.

- `score >= 10 && (player.health < 5 || items[0].ready == true)`
- `$return >= 100` on an explicit return line. The debugger checks the actual
  operand before the function returns and shows `$return` in Watch.

The debugger reads bound data and selected native MovieClip properties such
as `this._x`. Expression evaluation has no calls, assignments, coercion,
or user property getters. An unavailable operand can prevent a match.
Conditions on source points survive **Apply** and rebuild.

### Try a breakpoint and linked variables

Paste this into frame 1, accept it, then start Debug. Open **Source** and
press **F9** on `return total;`. Continue. The stack shows the function and
its caller. Expand frame 0 in **Tree** and select `total` to see `7`. Select
**Definition** to go to its declaration and **Next use** to return to the
reference. Under `target`, `payload` and `alias` lead to the same object.
Select the object and open **Links**. Step out and continue to see `DONE 7`
in **Output**. Stop the debug movie to finish.

```actionscript
var payload = new Object();
payload.count = 6;
var alias = payload;
payload.self = alias;
function bump(value) {
    var total = value + 1;
    return total;
}
var after = bump(alias.count);
trace("DONE " + after);
this.stop();
```

See the [local SDL regression](tests/check_local_movie_debugger.py) and the
[two-process movie debugger regression](tests/check_movie_debugger.py).

## Save and restore a debugging setup

In **Watch**, select **Save** and choose a new `.fvmdebug` file. The file
records source tabs, the selected tab, each caret and viewport, Watch
expressions and card positions, and configured source breakpoints with their
conditions. Dis records authored source locations. An instruction breakpoint
is saved as a PC with its owning module path.
The file contains debugger configuration. Values and stacks come from live stops.

Open the same movie or attach the same target, then select **Restore** in
**Watch**. The IDE opens the saved tab at its saved position and submits the
saved breakpoints to the target. DisVM keeps each PC with its exact module
path, including modules the resident will enter later. If the target reports a
truncated breakpoint list, the IDE reports that before saving.
[FlashVM state regression](tests/check_debug_state.py) · [Dis state regression](tests/check_dis_workspace_debug.py)

## Threads in a FlashVM movie

Select **Tasks** in **Watch** and pick **Timeline** or an `asinc` worker.
Pause, Continue and Step address the selected task. Each stop has its own token,
locals and stack. **Locals** and **Stack** in the local preview follow task
selection, and attached sessions also update the debugger's stack pane.
Workers share the matching movie's SWD and source breakpoints. Conditions are
evaluated against each worker's own locals. When a worker stops while the selected
task is running, the IDE follows the new stop. FlashVM retains the exact SWF
offset of imported frame actions, initializers and authored MovieClip and
Button event handlers. Source breakpoints and stepping distinguish identical
bytecode in different frames or events. You can attach
SWD after importing the main timeline or a separate SWF with its own nested
MovieClips. FlashVM matches the canonical SWF bytes, including when movies
reuse a DebugID. Functions declared in a mapped block carry their exact
declaration location into the worker.
When a source location cannot be established, the debugger shows AVM1 action
offsets.
See the [local regression](tests/check_local_movie_debugger.py) and the
[attached task regression](tests/check_flash_debug_tasks.py).

Use **Pause all** and **Continue all** in **Tasks** to control the timeline
and currently registered AS workers together. The task selection stays in
place. A pending pause reaches its owner at the next VM checkpoint.

## Source maps for loaded movies

Start the attached player with `--symbols main.swd` for the main movie and
repeat `--symbols-for loaded.swf loaded.swd` for each additional movie. The
player reads these explicit pairs from its local filesystem. The running SWF
still opens its assets through its ordinary `loadMovie` paths. FlashVM matches
the exact SWF bytes, and the IDE lists all sources in the same session.
If source paths collide, use the separate catalog entry under `/.swd/`.
[Paired regression](tests/check_multiple_swd.py).

Use **SWD** in Watch to add a matching SWF and SWD from the IDE workspace.
The attached timeline installs the map between VM calls. If it is held at a
breakpoint, continue it before installing a map. New workers and later movie
restarts receive the catalog. The pair is matched by canonical SWF bytes,
including when names collide.

## Attach to a target

| Menu item | Capability supplied by the host |
| --- | --- |
| **Flash** | A Styx mount of a separate player at `/debug-target`. The IDE opens `/debug-target/.state` and the required read-only `/debug-target/.debug-events` stream. |
| **Dis** | Three connected streams to an external DisVM started with `--debug-fds` and `--debug-events`. Pass the IDE's ends as `--fd 8 CONTROL --fd-wait 9 REPLIES --fd-wait 10 EVENTS` before the mounted launch separator. A delegated mount can supply the streams at `/debug-target/commands` and `/debug-target/replies`, `/debug-target/events`. The IDE selects the first available PID. |

For an external FlashVM player, select **Flash** and then **Cont.**. Attaching
for the first time pauses the timeline. **Pause** requests a stop at the next
action boundary. **Break** sets a breakpoint at the current action, and
**Clear** removes it when working with bytecode. The source controls are
described below. **Step** enters calls and **Next** steps over them.
**Detach** releases the IDE session. A stopped target remains available
for reattachment.

The desktop follows stops and resumes in the background. FlashVM reports
the AVM1 offset, the source and line when a map is loaded and the active
engine in each frame. DisVM reports the module path and the original Dis PC.

### Display for a Limbo or Dis target

In an active Dis session, choose **Debug → SWF display** and select a workspace
SWF. The IDE opens a playback-only stage at the movie's authored frame rate.
It holds the stage while an application task is paused, has a pending pause,
or is stepping. The existing display mount below can receive a SWF from the
application directly.

Start the target's presentation in an ordinary FlashVM window. Enable the
display clock capability on the **target** DisVM when it mounts that player.
With debugger descriptors supplied by the launcher, the commands are:

```sh
flashvm_styx_player --listen 127.0.0.1 7475 --window
disvm --styx-mount-tcp 127.0.0.1 7475 --at /screen --debug-display -- \
  --debug-fds CONTROL REPLIES --debug-events EVENTS --jit example.dis
```

The target supplies the output movie to `/screen/.upload` using the ordinary
player protocol. Attach via **Debugger controls → Attach Dis**. The Dis session relays clock
commands to its paired player. For a directly delegated player, mount its
control service in the IDE at `/debug-display`, for example with
`--library-bidir-fd FD --library-at /debug-display` on the IDE launcher.
The IDE uses `/debug-display/.state` for that route. The desktop's own
presentation connection at `/rpc` uses its independent clock.

**Pause** parks presentation ticks. **Continue** resumes them when Dis is
running. **Step**, **Next** and **Step out** leave the display parked while
the selected Dis frame advances. For external Dis attachment, supply
`--debug-events FD` to the target VM and grant the receiving end as
`--fd-wait 10 FD` to the IDE. A breakpoint or fault wakes the IDE for a fresh
snapshot. The IDE parks the display after it confirms the Dis stop. Without
the event stream the attachment is refused; closure ends the attachment.
The in-process Dis provider waits on its own launch revision with
`Limboscript.debugrecv`. For FlashVM, the delegated `.debug-events` fid blocks
until a new revision. Both remote sources retain their stream across image
reload, and closure detaches. No attached provider uses an idle status timer.
Remote step/pause admission returns the latest snapshot without retrying.
The monitor requests another snapshot when a revision is published;
admission is not proof of a new stop. In-process Dis uses a separate
scoped event cursor. A Dis replacement acknowledges its native entry
stop before the IDE restores breakpoints.
The status pane shows the last acknowledged display mode. The player continues
to serve the application's Styx requests while its frame clock is paused.

Stopped AS workers are parked on their native lifecycle condition, with
explicit wakeup for commands, Watch requests and cancellation. The synchronous
Watch and timeline edit paths no longer use short timed retry loops.

- [Set up the notification stream](../disVM/runtime/debugger/debug-events.md)
- [FlashVM protocol and command example](../flashVM/doc/STYX_RPC_DEBUG.md)
- [DisVM supervisor](../disVM/runtime/debugger/)
- [DisVM live process regression](../disVM/runtime/test_retained_debug.py)

## Watch

On a locally debugged movie's paused timeline, **Edit value…** is available
from **Locals** and **Watch** for materialized numbers, booleans and strings.
Enter a replacement of the same type. The debugger applies it in the guest
owner and takes a fresh snapshot at the same instruction. **Copy value**
copies the displayed value to the IDE clipboard.

Open **Debugger controls → Panels** to bring the independent panel forward. In the paired
IDE, use **Locals** to expand a stopped frame and follow a reference. A repeated
object number denotes a shared object. A cycle ends the current branch.
Select an object, then open **Links**. Click a neighboring node to follow it.
The list below the graph retains every captured edge, including distinct
fields that point to the same object.
Choose **Watch this field** to keep a display in **Watch** at later stops of
the same target. **Partial snapshot** means the initial copy reached its budget
or encountered an opaque object. In a stopped FlashVM timeline or `asinc`
task, right-click an object or array and choose **Read more fields**. Earlier
pages remain visible, and the IDE reads the requested range again at later
stops where the same expression is in scope. Changed fields are highlighted
against the previous stop. Reads copy own data on the selected VM thread.
Property getters and live bindings are outside this view.

The AVM1 view shows materialized arguments, local variables and own data
properties. For DisVM, choose a resident in **Tasks** and a retained frame in
**Stack**. The first eight frames show their function and line when symbols
are available. **Locals**, **Links** and source navigation follow the chosen
frame. Pause and Continue address the selected resident. Step and Step out act
on its execution frame. The shared SWF display stays paused while any resident
in the session is retained, requesting a pause or stepping.

Dis Watch uses the compiler's layouts for the selected frame. For a saved
Dis image, build with `limbo -g` and keep the matching `.sbl` beside the
`.dis` in the target namespace. The IDE supplies the map automatically for
a debug run built from an unsaved buffer. **Locals** and **Watch** show named
fields inside nested ADTs, tuples and typed list nodes (`head` and `tail`).
References to the same object have one identity in each captured graph.
Pick ADTs show their common fields and the fields of the active tag. Named Watch
expressions stay bound to their source names when frame offsets move.
Without symbols, the raw view shows byte offsets and bounded values.
**Decimal**, **Hex** and **Binary** display the unsigned bits of words
and bytes exactly. [Typed Watch regression](tests/check_dis_typed_watch.py)

For an array or slice, the first snapshot shows the length and an initial
range. Right-click it in **Locals** or **Watch** and choose **Read more
fields** to load the next indices. You can independently pin and edit a
number inside a loaded element. On the next stop in the same scope, Watch
reloads the range you opened and highlights the changed leaves. Link
identities are shared within a copied page.
After **Apply** replaces the debugged Dis root, the IDE reads its remembered
ranges again when the new task stops in the same source frame. Those ranges
show the new task's values. This also applies to an attached DisVM that
supports reloading. [Local IDE regression](tests/check_dis_paged_watch.py)
· [Attached reload regression](tests/check_attached_reload.py)

In a retained Dis frame, **Edit value…** changes a declared `byte`, `int`,
`big`, `real`, or a complete short `string` from **Locals** or a **Watch** card.
Select a field
inside a record, tuple, list node, array or slice, enter the new value and choose
**Apply**. Integers accept decimal, `0x` hexadecimal and `0b` binary input.
Reals accept finite values such as `-1.25e2`. String edits accept one line of
up to 40 UTF-8 bytes when the original fits in the copied preview. The debugger checks the same
task, frame, stop and previous value before writing. Watch refreshes the
edited field and its visible aliases on that stop.
[Dis edit command](../disVM/runtime/debugger/watch-edit.md)

### Navigate Limbo source

Create a draft with **Files → Limbo**. If you already entered Limbo in an
unsaved ActionScript document, use **Build → Use Limbo**. The editor keeps
the text and its undo history and uses Limbo for highlighting and the next
build.

On a build error, the editor highlights the reported source range and
places an arrow tooltip by it. The code viewport keeps its full height.
For an unsaved Limbo include, the editor checks the exact buffer used in the
build. **F8** returns to the highlighted range while that text still matches.

On the right shelf, **Build → Compile** checks the selected source.
**Build → Build** produces a Dis image for Limbo or a SWF for ActionScript.
**Build → Test** builds an open `.b` program, including a new Limbo
document, and opens a **Run · filename** console inside the IDE. Both stdout
and stderr appear in the transcript. Type in the console and press Enter to
send a line to stdin. Press Ctrl+D with an empty input line to send EOF and
keep reading the remaining output. Closing the console stops a live run.
Build and Run compile editor snapshots in memory. Additional sources are read
through the caller's VFS namespace. The resulting image is passed directly to
the running console.
[In-memory launch with redirected I/O](../disVM/runtime/LIMBOSCRIPT-RUNSTDIO.md)

An editor `.b` buffer without `implement` runs its top-level statements in an
implicit `init()`. For example, paste the following into a new Limbo document
and choose **Build → Test** to see `ab12` in the IDE console.

```limbo
include "sys.m";

sys := load Sys Sys->PATH;

sys->print("ab12\n");
```

Use `->` to call a function exported by the loaded `Sys` module. Breakpoints
refer to the lines in the editor buffer.

**Debug → Start** builds the current editor buffer and stops its entry in a
child task of the IDE's own DisVM. The console keeps the same standard input
and output controls as Test. Select a task and stack frame in the debugger to
inspect its locals. **Debugger controls → Attach Dis** remains available for an independent
target with an existing debugger connection.

To edit a local entry buffer, choose **Show in editor** in the debugger's
source menu and click **Apply** in the editor. The IDE retains the exact
revision in memory. **Continue** builds it and starts the new task with the
relocated breakpoints. **Step** and **Next** leave the new task stopped at
entry. The previous task and its children retire after the new run is ready.
The console, source tabs and Watch cards stay open. A build error preserves
the previous stop and highlights its source range in the ordinary editor while
the buffer matches the compiled revision. For a named Limbo build, open named
include editors take precedence over the corresponding workspace files and SDK headers. The IDE
uses their current buffers for Compile, Build, Test, Debug and the next rebuild
after Apply. A local Apply keeps the edited sources in memory.
[Compiler interface](../disVM/runtime/FIRCOMPILER-COMPILEWORKSPACE.md) ·
[Paired IDE regression](tests/check_dis_workspace_debug.py)

The same shelf commands use the ActionScript compiler and the movie viewer
when an ActionScript editor is selected. Debug opens AS1 and AS2 movies with
their matching SWD. For an `.as3` editor the native project compiler emits
SWF 9 with ABC source locations and a copy of the exact selected source
buffers. The source view follows stops into linked modules. A selected
Flash scene uses the scene build and player.

For local AS3 projects, **Show in editor** opens the exact source copy from
the current build. **Apply** stages the edited buffer in memory. Continue
rebuilds the project and restores line points before execution. Step keeps
the replacement at its first mapped line. A rejected build shows its
diagnostic and keeps the original stop. The source group and Watch cards
survive an accepted replacement. ABC points also reach `asinc` tasks, whose
mapped source and local values are shown at a separate stop.
[Local AS3 regression](tests/check_as3_desktop.py)

On an attached player, pass `--symbols Project.sources` with the SWF 9
from the same native Debug build. Breakpoints use the authored project
paths, including the entry's real filename. The attached view can read
the compiled source snapshot and step into linked code with the stack
and local values from that stop.
[Attached AS3 regression](tests/check_as3_attached.py)

For an independently launched target, compile with debug information and make the matching
`.sbl` and authored source available in the IDE's VFS.

```sh
limbo -g -o example.dis example.b
```

The IDE looks for `example.sbl` beside the resolved module path, then at
`/example.sbl` in the IDE workspace for a different target namespace.
Relative source paths resolve from that map's directory. Keep the executable
and symbols from the same build. The debugger checks module name and instruction
count. Scripts launched from `.bs` already hold their symbol map in memory.

Attach with **Debugger controls → Attach Dis** to open the root source as soon as the IDE can
read it. Subsequent loaded modules add their source tabs to the same group.
Launch the target with [`--debug-at-entry`](../disVM/runtime/debugger/debug-at-entry.md)
to set points before the first instruction runs. To include a `.dis` module
before it loads, put a line in `/.flashvm-dis-modules` in the IDE workspace.
For `child.dis` use `child.dis<TAB>/child.sbl`, with a literal tab. A relative
target path starts in the root module's directory. The map path points into
the IDE's own VFS.

The gutter or **F9** sets and clears a breakpoint on an exact executable line
identified by the matching map. The marker appears after the VM confirms
the point. **F5**
continues, **F10** steps over, **F11** steps in, and **Shift+F11** steps out.
With source symbols, Step and Next skip forward instructions on the current
line. **Debug → Dis op** and **Debug → Dis over** step by Dis instruction.
Step and Next also use instructions if the source map is unavailable.

Right-click a source line and choose **Breakpoint condition…**. Use named
numeric locals, ADT fields, fixed array and slice indices, and `== nil` or
`!= nil` on references. Join up to eight comparisons with `&&`, `||`, `!` and
parentheses. For example, `count >= 3 && values != nil && values[1] == 42`
reads the array element only when the two earlier comparisons succeed.
A regular condition runs before its instruction. On a numeric return line,
`$return >= 7 && state.amount > 0` runs at the return instruction after the
result has been written to a checked caller slot. This requires an executed
scalar return store. An unavailable operand stops with a diagnostic. When a supported Apply rebuild can
locate the original breakpoint in the new source, the IDE recompiles the
saved expression against the replacement map.

- **Source** reveals the stopped line in the debugger's source tabs.
- **Definition** goes to the declaration of a selected named local.
- **Next use** goes to the next reference within the declaration's scope and
  wraps at the end. The lookup skips comments, strings and qualified member
  names. A shadowed or otherwise ambiguous name yields a message in Watch.

Navigation uses the current editor revision. A result from a superseded
stop or changed buffer is discarded. An IDE with a separate workspace can
open a local copy of the exact source used to build the remote module.

[Two-process Watch scenario](tests/check_paired_watch.py)

### Navigate ActionScript source

Start the debug target with `flashvm_styx_player --symbols movie.swd` in
addition to its connection options. Use the SWD generated for the SWF's
DebugID. Expose the corresponding `.as`, `.as1` or `.as2` file in the IDE's
workspace and attach via **Debugger controls → Attach Flash**. The IDE tries the authored name
and then the same basename at its workspace root. The Watch **Source**,
**Definition** and **Next use** commands use this file and the copied
innermost AVM1 frame. [SWD loading and .state fields](../flashVM/doc/STYX_RPC_DEBUG.md#load-source-symbols)

With the matching SWD loaded, put the caret on an executable line in the
saved AS1/AS2 source and choose **Debug → Break**. **Clear** removes that
point. You can set points before starting the paused movie. With a debugger
pane active, Break/Clear use the last observed stop.

A red dot beside a line number shows a source breakpoint confirmed by the
player. Dots follow the scrolled lines. Clearing a point, replacing the
movie or detaching refreshes the markers from the selected target.

At a mapped stop, **Step** moves to the next source line or enters a call.
**Next** steps over calls. Explicit breakpoints in called functions still
stop the target. At an unmapped stop the same buttons step by AVM1 action.
**Source** in Watch takes you to the current stop.

## Inspect and edit a stopped source

Hover over a variable or a property to see its copied value. Place the caret
on its name to expand the ancestors, scroll the Watch tree to the field and
select the row. Changed values keep their own color even when selected.
**Find value** in Watch suggests qualified field names from the current stop.
Click a suggestion or select it with the arrow keys and press Enter. **Find
symbol** in the source shelf uses the same controls. Drag the shelf's right
edge to change its width.

Right-click a source line and choose **Show in editor**. For a scene authored
in the IDE, the editable AS2 window centers that line. **Apply** checks the
source and commits it to the correct Stage or MovieClip frame as one Undo
item. **Cancel** discards the draft's remaining edits. The next Continue or
Step builds a fresh debug movie, remaps line breakpoints and keeps the source
tabs and Watch pins. A build error leaves the previous stop available.

For an attached VM, **Show in editor** opens the resolved workspace file in
its usual language editor. **Apply** stages the exact editor revision in the
virtual workspace if the file still matches the last saved copy. Continue and
Step use those staged buffers, including edited includes and child scripts.
**Cancel** restores the buffer and selection from the start of the edit or the
last successful Apply. Use the ordinary editor's **Save** command to write the
source file.

### Rebuild an attached target

Put the build entry on the first line of `/.flashvm-debug-project` in the
IDE's workspace.

| Target | Recipe | Runtime setup |
| --- | --- | --- |
| FlashVM scene | `flash-scene /project.swlp /scripts.txt` | Use a full SWLP1 plan plus a source-unit list in the IDE workspace. |
| FlashVM timeline | `flash /main.as2` | Select the timeline in a paired player with rebuild support. The built-in AS2 build links a single-frame movie and its SWD. |
| DisVM root | `dis /main.b` | Attach through the private `--debug-fds` pair. Set `DVM_DEBUG_RELOAD_IMAGE` to an absolute `.dis` name to authorize replacement and identify the loaded module. |

For `flash-scene`, list one `unit path` per line in `scripts.txt`. A script
path can be absolute in the workspace or relative to the list. Use
`A @unit` for its action operand in the plan. The IDE recompiles those
AS2 sources and passes all other SWLP1 records, including the root and sprite
timelines, artwork, exports and embedded resources, to the scene linker.
After `flash-scene`, add a `movie` line for each independently built SWF the
project loads. For example, a movie that requests `/assets/hud.swf` can use
this project file.

```text
flash-scene /project.swlp /scripts.txt
movie /assets/hud.swf /hud.swlp /hud-scripts.txt
```

The first path on each `movie` line is the canonical path on the connected
player. The scene and script list are paths in the IDE workspace. Up to eight
such movies can be compiled with the root. The player validates the entire
SWF/SWD upload before accepting it, exposes the new sources before the child
movies are loaded, and serves the rebuilt assets within the playback session.
Other assets use the target's ordinary VFS. The rebuild needs a connected
FlashVM player advertising `debug.project=FVP1`.

Continue builds and starts the new image with its relocated breakpoints. Step
and Next begin the new execution and stop at entry. Compilation errors leave
the original stop available. The debugger refreshes the source tabs in place
and keeps their history and Watch displays. It reports breakpoints whose lines
no longer have executable instructions.

The Dis recipe uses the named Limbo compiler and resolves includes in the
workspace. Keep the original `.sbl` accessible to the IDE to relocate root
module breakpoints. The debugger transfers the replacement image and symbols
through the private debugger descriptors into the target's memory. The image
name and its alternating `.next.dis` form identify modules in its catalog.
Older project recipes with a third path are also accepted.

Apply queues the change for the next execution command. On a direct private
pipe or an ordinary Styx-mounted launch, Continue or Step replaces the
application inside the existing DisVM. A mounted launch retains its Styx
session and namespace. The debugger stages the new root at entry and retires
the previous root and its tasks once the new root is ready. A refused build or
image leaves the old stop available. For both attached runtimes, a located
compiler error highlights the matching editor range, including an edited Limbo
include or a script in a loaded child SWF. [Attached reload regression](tests/check_attached_reload.py)

Flash workers and Dis socket attachments use the ordinary run controls.

## Debug asinc tasks

Attach to the paired FlashVM player and start the movie. **Debugger controls → Panels**
has a **Tasks** tab with the timeline and the current AS workers. Select
a worker, then use **Debugger controls → Pause**, **Step**, **Next** or **Cont.**.
The **Tree**, **Links** and **Pins** tabs show the selected stop. Selecting
another worker preserves any stops already held. Select **Timeline** to
control the movie again. This debugger executes AVM1. SWFs that require
AVM2/ABC execution remain outside the supported runtime.

A worker accepts a pause at its next AVM1 checkpoint. A task waiting in a
native call can report a pending pause until the call returns. Worker
stepping uses AVM1 actions. Source breakpoint markers show the timeline
context's SWD points. [Compiled task regression](tests/check_flash_debug_tasks.py)

## StyxRPC

Start both hosts with `STYXRPC_DIAGNOSTICS=1`. Open **Debugger controls → StyxRPC** to
sample the C SDK transport and the peer's named registry. The report shows
the attached player or, when using a Dis target, the IDE's own paired link.
Server turns, pending I/O, maximum dispatch time and queued reply bytes
come from the server. Named queue occupancy and traffic come from the peer.

[Counter definitions and C/Limbo access](../lib/styxrpc/DIAGNOSTICS.md)

## Live profile

Select **Debug → Profile** to sample the attached target. A paired IDE with
no attached target reads its own FlashVM player through `/rpc/.state`.
The session reads the snapshot on its own thread. The desktop continues
handling input and reuses the same read-only panel for later samples.
Use Page Up and Page Down to inspect the rest of the report.

The FlashVM panel shows owner CPU, resident memory and the longest GC
capture and commit turns since context creation. The DisVM panel
shows the busiest sampled OS thread and resident memory on Linux. A first
CPU sample establishes the baseline for the next one.

Start the target with `VM_FUNCTION_PROFILE=1` to collect the function rows.
The panel shows up to six sites by aggregate elapsed time, with call count,
total and maximum duration. These durations include nested calls and
waits. Sites without a completed call do not contribute a row. Both a
running target and a retained stop can be sampled. A read preserves the
current stop and the accumulated timings.

- [FlashVM state fields](../flashVM/doc/STYX_RPC_DEBUG.md#live-function-timings)
- [DisVM command](../disVM/runtime/DEBUGGER.md#live-profile)
- [Desktop profile fixture](tests/paired-profile.as)
- [Desktop profile reader](dis/bridge/idedebug_profile.b#L143)
