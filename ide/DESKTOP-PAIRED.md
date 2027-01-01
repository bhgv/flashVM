# Menu 8 desktop on two VMs

**0.3046.** The [desktop replay](tests/paired-sdl-as3-camera.c) reverses the wheel while Dis is paused. After Dis resumes, Ctrl+O covers the middle of the drawing. The replay verifies the [common file dialog](tests/paired-sdl-as3-input.h), visible edge, fixed shelves and minimap. After Esc it checks the original drawing again, then jumps on the minimap and drags the desktop.

[Checking the IDE 3D driver](../flashVM/doc/STYX_RPC_PLAYER.md#mesh-renderer). Run `./8.sh --list-renderers` to identify the driver. Use `./8.sh --renderer auto` for GLES and CPU counters on exit.


Building the paired IDE on Linux64 requires CMake 3.10 or later. Set `CMAKE` to select a different executable.

[Русский](DESKTOP-PAIRED.ru.md) · [Entry points](https://github.com/bhgv/flashVM/blob/master/ide/ENTRYPOINTS.md)

The paired IDE runs Limbo `.dis` modules in DisVM and an ActionScript `.swf`
in FlashVM. The machines exchange data through their standard Styx RPC
channel. On Linux64, build `desktop-ide` and select menu 8 or `--launch desktop`.
The application package contains SWF, Dis modules and companion resources.
Its launcher runs the ordinary DisVM and FlashVM processes. It starts
the FlashVM listener first in a private directory. When it announces the
socket, DisVM mounts the channel, uploads the startup SWF and starts the IDE.

```sh
python3 build-menu.py --projects desktop-ide --backend cmake --launch desktop --document "example.b"
./8.sh --jit --new "drawing.svg"
```

The application lives in `out/desktop-ide`. Its default executables come from
`out/disvm-runtime/disvm` and `out/flashvm/flashvm_styx_player`. The latter
comes from the same FlashVM build as the console and SDL players.
Set `DISVM_EXECUTABLE` and `FLASHVM_STYX_PLAYER` when using VM installations
elsewhere. Pass `./8.sh --out DIR` to select another application installation.

The launcher uses the selected file's directory as the live workspace. With
no selected file it uses the current directory. DisVM exposes the package at
the read-only `/ide-assets` path. Before uploading the SWF, the Limbo entry mounts
`/ide-assets/fonts` at `/fonts` in the namespace shared with FlashVM. The
installed default is Noto Sans Mono at `/fonts/default.ttf`. When the source
directory uses the original Noto filename, Limbo binds it at that same path.
The directory can come from a companion archive. [Limbo startup](dis/app/desktop-paired.b)

The launcher defaults to `--jit` for both VMs.
Pass `--no-jit` to select the interpreters. DisVM discovers any companion
asset image beside `desktop-paired.dis` at startup.
[Companion volumes](../disVM/runtime/VFS-VOLUMES.md#ide-assets-in-archives)
For deterministic local probes, use `--headless --capture frame.ppm`.
With a `--no-player` build, use `--headless` to start the application.

On disk, `out/desktop-ide/help/` contains compressed volumes. DisVM mounts
them under `/ide-assets/help` before the IDE starts. Articles and tutorials
share a volume with their SVG illustrations. The catalogue volume carries
the declarations, search index and shortcuts. To regenerate the volumes
from source and load them on the next IDE start, run this command.

```sh
python3 ide/build_desktop_help.py out/desktop-ide/help
```

The DisVM job of an open editor can move through a second Styx mount while
the original FlashVM window remains open and accepts input. See [move an open DesktopIDE](../disVM/examples/live-migration/README.md#move-an-open-desktopide).

## ActionScript presentation variants

Menu **8** and `./8.sh` default to AS3. This also works with a standalone
`desktop-ide-as3` package containing the movie and Dis modules. Select **8a**
or run `./8.sh --as2` for AS2. The installed `run-desktop-ide.sh` accepts
`--as2`, `--as3` and `--assets DIRECTORY`. The last selection wins.
Compiler-free builds and standalone AS2 packages start AS2.

[AS3](as3/README.md) · [AS2](as2/)

## Build, Debug and Terminal

In the terminal, drag the vertical scrollbar, use the mouse wheel, swipe
with two fingers or press Page Up and Page Down to review output. New
input and output bring the prompt into view. The terminal runs Inferno
sh, including [file-backed mounts](../disVM/runtime/VFS-VOLUMES.md#mount-from-inferno-sh).
The SVG drawing pane has horizontal and vertical camera scrollbars for
the zoomed stage. They move the viewport without editing the drawing.

Use **Build → Build** or **F7** to compile the current source revision. An
error with a source location opens the file, scrolls to the error, highlights
the reported range, and shows the message in a balloon with a vertical pointer.
The balloon moves around the mouse pointer and leaves the caret row visible.
Press **Escape** or start editing to hide it. This also works for Limbo
includes. **Build → Error** or **F8** revisits the location and shows the message.
**Build → Log** opens the build output and shows errors without a source
location. The original source stays the build target when the build opens an
include or you switch to the log or terminal.

**Debug → Panels** opens the debugger windows. **Flash**
and **Dis** attach to the corresponding target, **Cont.** resumes execution,
and **Step** and **Next** advance it. [Debugger setup](DEBUGGER.md)

**Build → Term** opens the Inferno `sh` in the workspace. It includes the
standard `std` built-ins and `echo`, `cat`, `cd`, `ls`, `pwd` and `edit`.
The shell has its own working directory. Enter sends a line to standard input,
including when a foreground command is reading. Standard output and error
share the terminal transcript. Use Up and Down for command history,
Page Up and Page Down for scrollback, and Ctrl+D on an empty line for EOF.
Enter `./file.bs arguments` to run a Limbo script. An uncaught exception
prints its backtrace in the terminal and opens the affected source in the
editor. [Limbo scripts](../compiler/limbo/SCRIPT.md)

Use `edit filename` to open a file from the shell's working directory in a
code window. An already open file keeps its buffer and comes to the front.
Quote paths containing spaces. `.b` and `.bs` select Limbo, `.m` uses Limbo
highlighting, and `.as`, `.as1`, `.as2` and `.as3` select their ActionScript
dialect for Build. Other extensions open as plain text.

```sh
echo 'hello' | cat
echo 'saved in the workspace' > output.txt
cat output.txt
edit 'src/main file.b'
```

Run a workspace command with `./program.dis` if it exports the standard
Inferno `Command.init` entry point. The terminal supports line input and
text output. Closing its window and opening **Term** again starts a new shell.

Limbo **Test** and **Debug** launch the compiled buffer in memory. Relative
`load` paths start in the workspace's VFS working directory with its mounts.
`include "api/contract.m"` supplies the type declaration. An expression such as
`load Service (folder + filename)` chooses the implementation at runtime.
[In-memory launch](../disVM/runtime/script_load.c) ·
[Namespace copy](../disVM/runtime/vfs/group.c)

## DesktopIDE crashes

If an unhandled exception escapes the Limbo desktop or the ActionScript
presentation, the corresponding VM writes the error and its stack to the
terminal that launched it. The launcher connects `desktop-view.swd` to
FlashVM. DisVM looks up the `.sbl` files next to its application modules.
Frames include function names where available, source positions and the
execution offset. FlashVM shows the nearest marked source line, which can
be the first statement of a large function. When symbols are unavailable,
the report still uses the available module or function name and offset.
An uncaught script failure in an ActionScript `asinc` task produces its own
report with the worker context ID and stack. The desktop receives the task's
failure through its usual completion callback. A cooperative stop during
task cancellation does not produce a backtrace.

The installed launcher also saves the latest report from each VM in
`$XDG_STATE_HOME/flashvm/ide-crash`, using `~/.local/state` as the default
state root. If the desktop survives, the **Crash Report** window opens as soon
as it detects the report. An outstanding report opens on the next launch,
ahead of the welcome screen. **Copy** puts the complete text shown in the
window on the system clipboard and in the IDE's editor clipboard, including
text on other report pages. Use **‹** and **›** in the title bar to change pages. Closing the
window acknowledges each displayed entry and leaves the saved files in place.
A new failure opens a report with pending entries. Previously acknowledged
entries stay closed even after another entry changes. The ActionScript owner
and its background tasks have separate report slots. During DisVM shutdown,
cancelled IDE reads retire without replacing an earlier Limbo report. The
launcher still records the original abnormal process exit.

Click a frame to open its source in a read-only window with the selected line
marked. The viewer reads installed script sources and files mounted in the
workspace VFS. On Linux the launcher uses `/usr/bin/addr2line` after a fatal
exit to save function names, file names and line numbers from the matching
FlashVM or DisVM executable. The `native-*-symbolized.txt` files retain these
locations across rebuilds. The viewer uses a symbolized copy when it matches
the raw report. It can also look up a clicked raw address in the exact
executable. Source jumps require the corresponding source files.

On Linux x86-64 and AArch64, both hosts save native reports for `SIGSEGV`
and `SIGABRT`. The report records the interrupted instruction and the available
frame-pointer chain. Addresses inferred from stack contents are marked
`[stack candidate]`, including after symbolization. The launcher also records
the process and signal if the host could not save a stack. On an abnormal exit
or Ctrl+C the launcher gives its VM processes two seconds to close before
reaping any that are still running.

To inspect an unresponsive desktop, run the `kill -USR2 PID` command printed by
the installed launcher in another terminal. Use the launcher PID printed in
that command. Each VM collects its own threads independently of the desktop
event loop, with a 600 ms reply budget. Open **Crash Report** after the UI
recovers, or read `threads-flashvm.txt` and `threads-disvm.txt` in the state
directory while it is unresponsive. Threads that cannot handle the sampling
signal before the deadline are listed as missing. Capture is bounded to 96
thread requests per process and the output marks its truncation limit.

For a separately started daemon, set `FVM_IDE_CRASH_DIR` to the same absolute
state directory for the daemon and the launcher to share reports. Request a
snapshot from such hosts by sending `SIGUSR2` directly to their own PIDs once
they are running on a supported Linux host with report storage configured.
[Backtrace and clipboard regression](tests/check_ide_backtrace.py) ·
[Native signal and thread regression](tests/check_ide_native_report.py)

To check the real system clipboard, run the backtrace regression in a shared
desktop session with the `flashvm_ide_clipboard_probe` test player and
`--clipboard-driver x11` or `--clipboard-driver wayland`. For the probe,
set `FVM_IDE_CLIPBOARD_EXPECTED` to a new temporary file. While the probe
runs, start the [independent clipboard reader](tests/check_ide_clipboard_peer.py)
under the same display backend with `--expected` pointing to that file.
It compares the complete clipboard selection from the other process byte for byte.

## Starting the daemon separately

Start the installed FlashVM Styx player from the workspace.

```sh
umask 077
session=$(mktemp -d "${XDG_RUNTIME_DIR:-/tmp}/flashvm.XXXXXXXX")
out/flashvm/flashvm_styx_player --daemon "$session/styx" --jit --window \
  --symbols out/desktop-ide/desktop-view.swd
```

After the `styx listening` message, run the client in a second terminal
with the announced absolute socket path.

```sh
sh out/desktop-ide/run-desktop-ide.sh --socket /absolute/path/styx --document example.b
```

The daemon serves one client at a time and waits for the next connection
after the client exits. Each connection gets its own SWF context. Press
Ctrl+C or send SIGTERM to close the daemon and release its socket.
Remove the private directory after the daemon exits. The daemon launch
sets its window, JIT and capture policy. The client launch sets DisVM's JIT mode.

For another program, use `disvm --styx-mount-unix SOCKET --at /rpc
-- --native-spawn program.dis`. The program receives the standard Styx
mount. The IDE bootstrap `desktop-paired.dis` reads its SWF, writes it
to `/rpc/.upload` and starts it through `/rpc/.state`.

## Graphics and input

ActionScript prepares display lists in FlashVM and hands detached drawing
commands to a native raster worker. The worker paints paths, text and
bitmaps, including the shelf thumbnails and zoomed SVG viewport. ActionScript
workers inherit the player's execution mode. A finished scene raster or drag
preview signals the owner through the session's local wake. The SDL owner
checks platform input and presents completed frames. Pointer events use the
geometry of the scene actually presented. Each code editor owns its text, input,
selection, search, undo, syntax colors and numbered viewport in a sleeping ActionScript
thread. FlashVM paints the resulting text and line numbers. DisVM serves the
workspace files and consumes snapshots for actions such as Save and Build. A
separate ActionScript thread handles the source channel. Full updates reuse unchanged native resources
for window and toolbar chrome. Labels remain live `TextField` objects.
The source worker reuses syntax colors for unchanged lines and for unchanged
tails after the lexer reaches the same state. Source, shell and drawing workers
release each capture slot after consuming its message, keeping the view in the pane.
The [shell model](as2/desktop-paired-shell-model.as) counts its transcript again only
after new output or a submitted line. The [TextField renderer](../flashVM/src/standard/text_display.inc)
copies glyph outlines that meet the visible rectangle. The full layout still supplies scrollbar ranges.
Code windows share a FlashVM clipboard for selections of up to 12,000 UTF-16 code units.
The same bounded `ItemView` batches carry the layout and palette descriptors.
The MovieClip owner applies one full-scene descriptor per turn and returns to
native input between descriptors. Document panes and labels containing the
separator travel individually.

### Dragging windows

ActionScript raises the selected window or MDI root with `MovieClip.swapDepths`.
It also raises an SDI pane on a body press before forwarding the press to the document.
Title controls and MDI tabs belong to their window and follow its transform
and hit order. The layout owner preserves the other windows' relative depth.
The native worker prepares reusable pane tiles when it presents the scene.
An independent preview worker composites those tiles at the latest pointer position while the full-scene worker continues.

Each movable pane keeps its own ActionScript `asinc` thread. It sleeps in
[`Async.wait()`](../flashVM/doc/ASINC_WAIT.md) between new placements.
FlashVM commits movement, depth and visibility locally and passes copied
state to the worker. A newer placement supersedes an unsent state for the
same pane. The SDL owner reuses one preview pixel buffer. Press and release
can present immediately. During motion the preview worker uses the newest
coordinates at intervals down to eight milliseconds, independent of the SWF
timeline. When the input FIFO is full, SDL can still wait for worker wakes
and native close. Adjacent redundant motion samples can make room for a
transition.

SVG documents, source editors and terminals have individual ActionScript
workers for their model and file commands. Test Movie and Output each start a
placement worker on opening and retire it on closing. The worker receives a
copy of visible window bounds. The display owner applies the returned
position and continues to own the shared MovieClip tree and hit testing.

On the right shelf, **Build → Test** runs the movie in a separate guest VM
thread. The display reads completed frames and trace output while the guest
processes copied input and frame requests. Closing Output leaves Test
running. A maximized SVG editor stays on the desktop table, keeps normal
stacking and moves with the table's pan and scroll.
[Maximized Test regression](tests/check_movie_test_maximize.py)

On release, FlashVM applies the final position to the local MovieClip tree
and keeps the final composite as the displayed geometry. A table with a
complete tile cache retains the same pane images, stage and rails for the next
capture. The owner updates the released pane's hit bounds and depth after the
preview worker hands back the final pixels. A drop in the shelf hides the
window in the same composite. FlashVM repositions the overview cards from
the current MovieClips after a burst. Ctrl+wheel and pinch over an SDI title scale
its subtree locally. When SDL resizes, FlashVM updates the canvas and paints a
preview while the new responsive layout arrives.

`WindowPlaces` mirrors the locally committed states for document input routing.
With channel credit, the owner encodes any pending placement or size directly
from its copied numbers if the worker has yet to publish it. The request carries a correlation ticket, up to 16
placements and seven eight-digit hexadecimal words per entry. The words are
pane key, signed table X/Y, selected document ID, hidden flag, window scale in
percent (zero preserves it), and publication sequence. DisVM applies each batch
in one typed layout request and returns its ticket and sequence in a short
receipt. A receipt leaves the visible scene and raster cache in place.
FlashVM merges still-pending placements into a later document scene before
displaying it. Responsive document layout, MDI membership and document
close decisions continue to come from the Dis application.
[WindowPlaces declaration](dis/bridge/idedesktop.m#L10)

The `--drag` SDL fixture drives six consecutive drags at fixed input
intervals with DisVM live. It then suspends DisVM, verifies 48 native translations,
performs 64 further placements, then raises and docks a second,
overlapping window. It times successive captures and checks the final
raster after resuming DisVM. The test then drives 150 mouse samples in an
editor body, moves its title and clicks Files. FlashVM combines queued motion
between changes of direction. DisVM reuses its layout descriptors and sends
an input receipt when the visible geometry and document selection are unchanged.
Once idle, ActionScript waits for a new event or scheduled work.
[Preview compositing and drop admission](../flashVM/src/styxrpc/player_view_raster.inc)

### Tool palettes

A toolbar press opens, closes or switches its palette before button release.
DisVM admits the press against the displayed layout ticket and sends a
[`PaletteView`](dis/bridge/idedesktop.m#L9) with the base ticket, next ticket and
descriptor count. The changed toolbar buttons and palette items use
`ItemView` batches of at most 1024 payload bytes. Each batch carries the
palette ticket, item ID zero and the count. The payload contains the item
ID and ordinary descriptor for each item, separated by U+001F. Recent-file
labels have control characters removed before grouping.

ActionScript [stages the drawer](as2/desktop-paired-palette-begin.as) above
the windows and [publishes it together with its buttons and ticket](as2/desktop-paired-palette-end.as)
on matching `EndView`. Existing source panes, thumbnails and vector clips
stay in the displayed scene. Commands with the same button dimensions and
style copy their shared MovieClip drawing and keep individual labels and
hit identities. Commands such as Files → SVG use the visible
palette cells. If a palette transaction is rejected, the receiver waits for
its `EndView` and requests a complete scene through the same command.
The `--text` check verifies that opening and closing Files retains the same
MovieClip scene and that a rejected update recovers. The `--vector` SDL check presses Files after
the first completed desktop frame. It measures the first presented palette
before releasing the button, then chooses SVG and Open through the painted menu.

## Open and save from the right shelf

Choose **Files → Open** on the right shelf to open a workspace file from any pane.
SVG opens in the drawing editor. Limbo and ActionScript suffixes select their
source language, and other text opens as plain text. An already open file
receives focus. A clean untitled SVG editor can take a selected SVG.

Click an editor to target **Save** or **Files → Save As**. The blue strip above
its title shows focus. The dialog names the document being saved. **Save**
writes directly when that document already has a filename.

Use **Workspace** and **Parent**, or choose a folder from the list. Double-click
a file or select it and click **Open**. Typing in Open filters the current folder.
For **Save As**, choose a directory and enter the basename. Replacing an existing
file requires a separate confirmation. The browser lists the DisVM workspace.
Image import, AS2 load/save and SWF export use the same dialog. The chooser
uses the shared window border and title bar.

## Window size and scrolling

Drag any edge or corner of a document window, MDI container or floating
MovieClip code window. An outline follows the pointer. Release to apply the
new size and reflow the body. The [border handler](as2/desktop-paired-window-resize.as)
sends one final rectangle to the [layout owner](dis/bridge/idedesktopgeometry.b)
in unscaled table pixels. MovieClip drafts apply their own size locally.

Double-click a title or use **View → Max/N** to fill the visible table from
the top of the desktop to the bottom inset.
The maximized window stays in the ordinary stack and pans with the table.
Use another window's thumbnail to bring it to the front, or drag the table
with the middle mouse button. Max/N restores the previous window geometry.

Shelf cards retain their width and resize according to the pane's aspect
ratio. Cards below move to accommodate the new height. Source and plain
text editors have vertical and horizontal scrollbars. Drag either thumb or
click its track. The wheel scrolls vertically and Shift+wheel scrolls horizontally.

[SDL window check](tests/check_window_controls.py) verifies both scrollbars,
window borders, thumbnail reflow and maximized stacking in code and text panes.

**Debug → Start** uses open MovieClip AS2 drafts and opens **Debug Movie**,
**Source**, **Watch** and **Output**. Source shows the compiled lines for
breakpoints. Watch displays variables at a stop and Output follows
`trace()`. The left shelf has a labeled entry for each debug window.
The right minimap marks its position in the same color. Click a shelf entry
or map marker to reveal its window on the desktop.
[Paired debugger check](tests/check_movie_debug_session.py)

## Verified paired path

With the terminal SDK, DisVM also builds `desktop-paired.dis`. Run it with the
module directory as the working directory, a presentation `desktop-view.swf`
in that directory, and the player's endpoint mounted at `/rpc`. The Limbo
launcher uploads the movie through `/rpc/.upload`, writes `start` to
`/rpc/.state` and enters `DesktopIDE.initpaired()` on the same owner. The real
`$Unibus.attach` then carries scene and input frames in both directions on
the existing libstyxrpc session.

For a direct TCP launch, run the first command on the presentation machine.
Run the second in the directory with the built `.dis` modules, `desktop-view.swf`
and `fonts/`. Use the listener's reachable address on both command lines.

```sh
flashvm_styx_player --listen 127.0.0.1 7474 --jit --window
disvm --styx-mount-tcp 127.0.0.1 7474 --at /rpc -- --native-spawn --jit desktop-paired.dis
```

The acceptance test below uses an inherited socket by default. `--tcp`
exercises the two native TCP commands on loopback. See the
[player reference](../flashVM/doc/STYX_RPC_PLAYER.md#start-over-tcp) for the
transport contract.

The acceptance test passes `--new "/Editor 1.txt"` to open a fresh document
and both editor slots. Without a document the application opens its welcome
page. The [observer](tests/paired-desktop-panes.as) checks individual and
batched items for both editors, the console and Help. It exercises the Files
palette, rejects one update, verifies recovery and resizes from 960 × 640
to 860 × 620 using the current scene ticket.

The test inserts `Яpaired`, waits for the text in the first editor and sends
Ctrl+Shift+S. Each modifier advances on an input acknowledgement for the
displayed view. In headless mode the observer binds the same file picker
that the window normally binds. It saves `paired-output.txt`, waits for the
new caption and restores the 960 × 640 layout before ordinary Quit.
The check requires the original desktop's acknowledged shutdown and checks the
exact bytes on disk from a fresh working directory. It runs with both
interpreter and JIT on the SDK-enabled executables.

From the repository root, configure `disVM/runtime` with the source-matched
`DVM_TERMINAL_LAUNCH_SDK`. Build the ordinary runtime and run the check.

```sh
cmake --build build/disvm-runtime --target disvm disvm_desktop_paired
python3 ide/tests/check_paired_desktop.py --disvm build/disvm-runtime \
  --player build/flashvm/flashvm_styx_player --as2 build/as2/view/as2_viewc \
  --fir build/fir --swl build/linker/swl
```

The check compiles the SWF with AS2 → FIR → SWO → SWL, copies the Limbo-built
modules into isolated working directories, and provides the two VMs with the
ends of one connected socket. Application behavior runs in the compiled Dis
modules and the SWF.

The headless observer uses a one-frame-per-second movie and posts shutdown
through `Async.post`. With `--text`, a second fixture publishes fragmented
cubic geometry through the packaged Dis mount across 48 views. It reads
FlashVM's native and interpreter entry counts, [background GC](../flashVM/doc/GC_BACKGROUND.md)
progress and owner capture and acceptance times from `/rpc/.state` before shutdown.

## Paired graphical desktop

Build the production preview with the same tools.

```sh
python3 ide/build_paired_view.py build/disvm-runtime/desktop-view.swf \
  --as2 build/as2/view/as2_viewc --fir build/fir --swl build/linker/swl
```

This movie handles `BeginView`, `ItemView` and `EndView`. It prepares MovieClips
at an inactive depth and publishes them only when the end record matches the
pending ticket, item count and vector count. The paired SWF links the original
AS recipes from [`as2/chrome`](as2/chrome), including the shaded stage, translucent
rails, layered window cards, title strips and glazed controls.
The renderer stages five layers. The table layer uses the Dis pan, scroll and
zoom anchor, so drawing and hit admission share the same coordinate system.
Grouped editors are real children of their MDI MovieClip. Their tabs use the
Dis layout and select the corresponding document owner. Ctrl+G groups an
editor, a tab click switches documents, and Ctrl+D detaches the current editor.
Standard TextFields draw each pane's title and body, along with the labels on
the workspace controls. The same scene that carries positions carries the text.
The visible editor's caret and selection come from the same completed scene.
FlashVM maps primary-pointer hits to Unicode scalar positions using that
field's shaped layout. DisVM validates the scene ticket and owns the edit.

FlashVM reads `/fonts/default.ttf` through its regular filesystem when it first
needs a default TextField face. The installed IDE requires the `FONTS` build key.
When multiple VM profiles are installed, the shared player entry prefers a
profile with fonts. The Limbo mount and bind run for both local launch and
`--socket`. [Default profile](../flashVM/DEFS.txt) · [TextField font resolution](../flashVM/doc/STANDARD_TEXT.md#fonts-and-ownership)

Run the player with `--window` for keyboard input, committed Unicode text,
mouse selection and vertical scrolling. Ctrl+wheel sends the existing zoom
gesture. Focus loss clears held modifiers in Dis. The native window close
button sends the normal Quit request, including the unsaved-document check.
FlashVM wakes for SDL input and the SWF takes ready events from `hostInput`.
DisVM's two native UniBus threads receive and send independently. A read
waits on the server until data is available. The managed controller parks
until either the wire or a local channel has work. An input transition
that preserves the layout ticket can use a small receipt. The desktop submits
new layout descriptors only for panes whose displayed fields changed.
The stock player dispatches the desktop from wire grants, incoming records,
native input and pending asynchronous work after the SWF initializer runs.
Input handling and scene publication continue between SWF frames. Each SVG
pane's `asinc` task receives its own copied vector payload and samples cubic
curves while the owner receives the remaining records. After `EndView`, the
owner applies whichever pane plans are ready in bounded drawing batches.
Shelf and map mirrors capture the staged sources after their geometry is
ready. MovieClips, focus and hit testing stay on the FlashVM owner. The
previous complete scene stays visible until the entire new scene commits.

An SDL resize at the head of the input queue starts an `asinc` task even
while a scene is being staged. A newer size replaces any unsent plan. The
owner attaches the current scene ticket at send time. DisVM recomputes and
returns the layout. FlashVM applies the acknowledged extent at `EndView`
and keeps the native window and input queue. A key, click or other event at
the head retains its place. The IDE accepts widths of 240–2048 and heights
of 160–2048 pixels.

The paired desktop starts independent AS2 workers for gesture encoding,
resize and SVG curve sampling. Native raster and preview each have a
worker. The FlashVM window owner applies pointer hits, live MovieClip tree
changes and SDL presentation. Executable AS1 and AS3 lowering and shared
nested capture storage are separate toolchain work.
[Executable `asinc` profiles](../compiler/ASINC.md#executable-profiles)

The left shelf and overview map show small rasters of the staged document
MovieClips, including their text. Docked panes and inactive MDI tabs keep a
local source for the shelf. The miniature and the full document appear with the
same completed scene. The viewport outline leaves the overview previews visible.
Click or drag the left cards to reveal or reorder documents. Click or drag the
overview map to move the viewport. DisVM owns all camera, ordering and focus
changes. FlashVM presents the new raster on each scene revision.

Add `--text --window` to the
repository check to serve the font and verify glyphs in the editor and console
after the resize and edit. `--capture` alone checks the pane, header and rail
geometry. The check links a separate ActionScript observer to the
same production drawing code. The production SWF has no scripted test inputs.
The prebuilt archive contains `desktop-view.swf` for live input and
`desktop-check.swf` for the automated sequence, with the font and its license.
To repeat the sequence, use
the check movie as `desktop-view.swf` in a separate copy of the directory.

On Linux the native acceptance fixture posts SDL2 key, focus, text and pointer
events into the live player. It runs the production movie with SDL's dummy
video driver, edits and saves `Я🙂paired`, and verifies the final selection,
caret and Ctrl+wheel zoom in both dispatch modes.

```sh
cc -shared -fPIC $(pkg-config --cflags sdl2) ide/tests/paired-sdl-input.c -ldl -o build/paired-sdl-input.so
SDL_VIDEODRIVER=dummy python3 ide/tests/check_paired_desktop.py \
  --disvm build/disvm-runtime --player build/flashvm/flashvm_styx_player \
  --as2 build/as2/view/as2_viewc --fir build/fir --swl build/linker/swl \
  --native-events build/paired-sdl-input.so
```

The editor cadence check posts text and held arrow keys into SDL2 from a
separate thread. It verifies ordered text and a Shift selection in a 456-line
source file, then reports event-to-frame timings in JIT and interpreter.
Use a player linked against shared SDL2 so `LD_PRELOAD` can observe its
frames. Without an X11 display, select `SDL_VIDEODRIVER=offscreen`.

```sh
cc -std=c99 -shared -fPIC $(pkg-config --cflags sdl2) ide/tests/paired-sdl-editor-cadence.c -ldl -o build/paired-editor-cadence.so
SDL_VIDEODRIVER=x11 python3 ide/tests/check_editor_cadence.py \
  --disvm build/disvm-runtime --player build/flashvm/flashvm_styx_player \
  --as2 build/as2/view/as2_viewc --fir build/fir --swl build/linker/swl \
  --native-events build/paired-editor-cadence.so
```

To exercise the installed SWF, font and executables, run the same SDL2 fixture
against the package. This check runs both JIT and interpreter. Add `--tcp` to
use the two stock TCP entry points on loopback.

```sh
SDL_VIDEODRIVER=dummy python3 ide/tests/check_paired_desktop.py \
  --installed --disvm out/disvm-runtime --native-events build/paired-sdl-input.so
```

Run the maximized scrollbar check with the same fixture and a player linked
against shared SDL2 so `LD_PRELOAD` can inject events. The test checks the
terminal's rendered thumb after a wheel step, two SDL contacts and a mouse drag.
It also verifies that the terminal follows new text and output, both SVG thumbs
move the drawing after zoom and the reset button restores the viewport.

```sh
SDL_VIDEODRIVER=dummy python3 ide/tests/check_maximized_scrollbars.py \
  --disvm out/disvm-runtime --player build/flashvm/flashvm_styx_player \
  --native-events build/paired-sdl-input.so
```

Add `--mdi` to the build-tool invocation of `check_paired_desktop.py` to resize the SDL window from 960 × 640 to 860 × 620,
edit two documents by switching tabs, detach and rejoin one editor, and verify
both saved byte sequences plus the final active tab and editor raster. The
observer waits for committed tab focus and a loaded Save dialog before
queuing each dependent SDL action.

Use `--stage-resize` in the build-tool invocation to check the Stage API
independently. The observer checks `Stage.width` and `Stage.height` before
and after the native resize, waits for the IDE to acknowledge the viewport,
and compares the resized rasters from the interpreter and JIT.

Use `--thumbnails` with `--native-events` to dock a grouped pair, reopen both
documents through the shelf, save independent edits, navigate with the overview
and reorder a card. The final frame checks source ink inside both cards, including
the inactive tab's moved preview, and the overview image and viewport outline.

## SVG documents on the pair

Choose Files → SVG or press Ctrl+Shift+N to create a vector pane with a white
page. Pick a tool in its left palette, for example Rect, and drag on the page.
The right palette holds the colors. The bar above the rulers holds the editable
X, Y, W and H fields or the Node tools. Ctrl+O opens an existing SVG and Ctrl+S
saves through DisVM.
Ctrl+G places the document in its own graphics MDI group.
[Geometry and pane controls](VECTOR-EDITOR.md#edit-several-objects-and-their-appearance)

Select a figure with **Obj**, then click **ID** or press **Ctrl+I** to give
it a script name. Save keeps the name in the SVG. The
[object ID guide](VECTOR-EDITOR.md#object-ids) covers ActionScript and Limbo
lookup, renaming and clipboard behavior.

Right-click or long-tap the artwork to make it a MovieClip or open its code
window. The **Library** tab can edit and place instances and change the
definition's linkage ID. [MovieClip artwork and ActionScript](MOVIECLIP-AUTHORING.md)

The geometry travels on the same UniBus session as input and scene descriptors.
Dis declares the snapshot ticket, pane, document revision and byte count,
then sends consecutive fragments before `EndView`. ActionScript starts
preparing each pane as soon as its last fragment arrives. The new scene
becomes visible after every declared stream has been drawn on its staged
MovieClip. Cubic SVG paths retain their original controls in Dis. FlashVM
uses a segmented approximation for display.

In the AS3 desktop, `VectorView` carries a reuse flag when the same pane owner
already received matching geometry, including the camera and overlays. The view
keeps those bytes and applies the current revision, paint and timeline metadata
at `EndView`. If only part of the stream changed, `VectorBegin` can name one
identical block from the same owner's preceding geometry. The declaration
carries the reconstructed size and the new geometry serial. The optional block
carries the preceding serial, old and new offsets and byte count. Fragment
offsets count the bytes actually sent. The viewer assembles the checked block
at `EndView`. A new owner or recovery from a missing base receives the full stream.

The two buttons on the right of the vector pane header turn the magnifier
on or off and reset the camera to the fitted page. ActionScript tests the
buttons before starting a title drag. The close button occupies a separate
depth inside the pane. In magnifier mode, use
the wheel over the page to zoom around the pointer or drag a rectangle to
fit an area. You can resume drawing at the new scale. Limbo owns the camera
and sends its scale and centre with the vector stream. ActionScript uses
the camera for both presentation and inverse pointer mapping, including
inside an MDI parent. Zoomed paths are rasterized into the fixed page
viewport before presentation. The camera stays out of SVG and document
history.

Use `--vector` with `--native-events` in the command above. The check reads
the editor title and console pixels before injecting any input. It opens a
filled SVG with a cubic across multiple fragments, sets the ruler zero, edits X
in the property bar and adds a rectangle. It saves and compares the SVG and
pixels in interpreter and JIT modes.
`--camera` also exercises wheel zoom,
rectangle fitting, reset and drawing at the same screen position with two
different cameras. The native event fixture supplies input only.

### Dragging a Watch card or a MovieClip

The AS3 Watch captures the board and the held card in separate bitmaps when
the pointer starts moving. It presents only the Watch pane through the desktop
raster stack. Release restores the interactive views and recomputes the links.
The AS2 Watch moves its existing cached MovieClip or board and rebuilds it
on release. Both views keep their independent clipping and camera.

AVM1 and AVM2 script drags use the shared renderer's transient bitmap cache
for the dragged subtree, including nested clips. A matching translation uses
the cached pixels in painter order. Live paint changes invalidate the tile.
Recordings that exceed the raster cache budget, or effects the cache cannot
isolate, use ordinary rendering. The authored cache setting remains intact.

### Local Brush and Pen preview

FlashVM records the delivered motion samples in a temporary MovieClip with the
current camera and tool style. On a stationary SVG canvas the native presenter
adds each sweep of the round tip to cached pane pixels. It allocates coverage
blocks as the tip reaches them. A mask of 16 samples per pixel keeps an edge
from darkening when the brush retraces it. SDL receives the changed rectangle.
The host can fall back to the recorded MovieClip after a layout change or when
a batch exceeds the immediate paint budget. Watch and other pane changes still
use their detached raster jobs. The hit ticket and document revision stay stable
during the stroke. SDL timestamps measure elapsed time independently of frames.

On release, a separate AS system thread fits the outline from copied samples.
Style and camera commands can complete while the fitting thread works. The
document worker commits fitted strokes in release order and records one Undo
entry for each. Save, Undo and the exit snapshot follow the pending strokes.
The physical **+** and **−** buttons send width changes on the SDL input
route. The `--ink` check observes wider and narrower previews while DisVM
is suspended. With the build tools, the test movie declares 1 FPS.

SVG samples carry a page position and elapsed milliseconds in one number per event.
The [geometry worker](as2/desktop-paired-svg-ink.as) keeps its copy after taking
the command and passes packed editable outline commands to the document worker.
The [document worker](as2/desktop-paired-svg-worker.as) keeps the released stroke
in its private job until commit. It reuses the [frozen SVG](as2/desktop-paired-svg-commands.as)
while the document revision stays the same, including when Quit follows Save.

Brush fits circular arcs to smooth runs of the sampled centerline. The fit
uses the captured camera scale to allow approximately one pixel of radial
error, within one to four page units at the retained knots. It follows each
arc with the inside and outside offsets of the round tip. The worker
intersects their boundaries with adjacent strips, tip circles and the page,
then keeps only the edges that separate filled and empty space. A
self-crossing stays filled and an enclosed gap becomes a separate ring.
The worker writes circular edges as editable SVG cubic Béziers.

Straight sweeps retain their cubic caps. A [page grid](as2/desktop-paired-svg-brush-grid.as)
finds nearby edge pairs for intersection, patches for coverage tests and
endpoints for stitching. The worker traces the exact geometry of those
candidates. A failure to close a ring falls back to the vector path of
overlapping round sweeps. Straight strip cuts across an existing fill
preserve the surviving cubic controls.

A new brush fill or filled primitive [joins overlapping fills](as2/desktop-paired-svg-merge-fills.as)
with the same opaque solid color and compatible outlines on the active layer.
The union uses the same sampled curve boundaries as the Boolean tools. Named
objects, symbol instances, independently styled strokes and paint above an
overlap keep their identities and stacking order. Undo restores the previous
paths in a single step.

The worker publishes only changed paths to FlashVM. The native MovieClip
`cubicCurveTo(cx1, cy1, cx2, cy2, x, y)` extension takes both controls and the
endpoint in clip-local pixels. Path recording appends one command per call.
The mounted file owner sees snapshots on file operations.

The right shelf, the left shelf and the table each have an AS worker. Pointer
motion changes their visible transforms immediately. The table mirrors its
final position after a short quiet interval or before another workspace
command. The shell's editable line and scrollback also have an AS worker.
Enter sends one complete line and stdout arrives in bounded deltas.

The SDL fixture offers `--chrome`, `--shell`, `--vector`, `--camera`,
`--overlays`, `--ink`, `--merge`, `--sweep`, `--curves` and `--long-brush`.
The curve case checks an open arc, a self-crossing and a circular hole in
saved SVG and rendered pixels. The long brush case draws 172 consecutive
segments, queues Save and Quit on release and checks the resulting cubic
fill and ten holes. The console case checks a line typed with the Dis process
suspended, then runs the command after resume.

On touch input, two fingers drag a window and three pan the surface selected
by the first contact. A two-finger distance change zooms a window, table or
active vector magnifier according to the starting area. Adding contacts
cancels the provisional tap or brush stroke. Lifting the first finger ends
the group and the remaining releases drain before the next gesture.
Consecutive drag moves can share a queue entry, while presses, releases and
scale steps retain their order.

Object selection caches its bounds. Node mode caches the anchors and Bézier
controls of the selected path. In a dense path, the active control follows
the pointer and the complete outline adopts its new coordinate on release.
The native raster worker can replace the changed pane's tile while retaining
the other panes. The SDL `--overlays` fixture cancels a stroke with a second
contact, moves one control in a 480-segment path and checks the resulting SVG.
The `--ink` fixture switches tools with DisVM suspended, then checks Undo,
Redo and Save. The `--camera` fixture also sends a two-contact pinch.

[Limbo launcher](https://github.com/bhgv/flashVM/blob/master/ide/dis/app/desktop-paired.b) ·
[Desktop controller](https://github.com/bhgv/flashVM/blob/master/ide/dis/app/desktop.b) ·
[ActionScript acceptance](https://github.com/bhgv/flashVM/blob/master/ide/tests/paired-desktop.as)
