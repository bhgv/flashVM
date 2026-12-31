[Global help for every component](../docs/GLOBAL_HELP.md)

# DesktopIDE source editor

Global help is available from the IDE: see the [shared reference and search](reference/README.md).

[Русский](CODE-EDITOR.ru.md) · [Paired desktop](DESKTOP-PAIRED.md)

DesktopIDE selects the language from the source path. `.b` and `.bs` use Limbo, `.as` uses AS2, and `.as1`, `.as2` and `.as3` select their named dialect. The same source tools are available in the AS2 drafts attached to SVG frames and MovieClips.

## Navigate and enter code

The **Tags** tab groups declarations by their enclosing function, class, ADT or module. Color identifies the kind, and the number at the right is the source line. Click the expansion marker to toggle a group. Double-click a tag to place the caret at its definition.

**Built-ins** lists the standard classes, objects and modules for the selected
language. **Extensions** lists additions from FlashVM and DisVM. Both tabs
separate functions and methods, properties and constants. Names are alphabetized
within each group. Expand a class or module to see its members.

Click an entry to select it. Right-click or hold a finger to open **Help**.
The floating help window displays Markdown, SVG figures and syntax-highlighted
code. Click a related article and use **Back** and **Forward** to return to the
same place. **Find** shows live suggestions from the catalogue, article text
and recent SQLite queries. **Copy code** sends the original example text to the
editor clipboard and the native clipboard when available.
In the AS3 desktop, **−** in the title minimizes help. Click its thumbnail on
the left shelf to resume reading the same article. **×** closes the window.
Drag the bottom-right grip of Help (also used for tutorials) to resize the
reader. The article, page, search and current reading position are retained.
Opening or reopening an editable example leaves Help open; use its shelf
card or exposed title to return. The reader is sized in logical table pixels
(560–2048 wide and 424–2048 high including chrome).
It uses the player's message locale or an explicit `FVM_IDE_LANGUAGE=ru` or
`FVM_IDE_LANGUAGE=en` setting. Double-click an entry to insert its name at the
caret. [Reference source and examples](reference/README.md)

Completion opens after a brief pause in typing. **Ctrl+Space** requests it explicitly. Rows show the name, declaration kind and origin. Arrow keys, Page Up, Page Down, the wheel and the scrollbar navigate the list. Enter, Tab or a click applies a row. Escape closes the list. Completion replaces the current name prefix and preserves an existing member qualifier such as `sys->`.

On the AS3 desktop, right-click the source and choose **Complete** to bring up the
same list. Right-click a suggestion to insert it or open its installed Help or
Tutorial when the suggestion comes from the API catalogue. In **Tags** and
**API**, focus the shelf and use Up and Down to select a row, Left and Right to
collapse or expand it, and Enter to jump to a declaration or insert an API name.

Double-click a line number to select the whole line, including its newline when
present. Right-click a number for breakpoints and bookmarks. **F2** toggles the
breakpoint at the caret. Drag selected text to move it. Hold Ctrl when releasing
the mouse to copy it. In **Movie Source**, **>** points to the next line the
guest will execute. Open **Graph** from Watch to follow incoming and outgoing
references of the selected object in the current debugger snapshot.

Scroll with a vertical or horizontal thumb, a track click, or the wheel. Hold
Shift to scroll horizontally. The viewport follows the caret when it reaches an
edge, using the shaped text coordinates of the current font. The
[window controls guide](DESKTOP-PAIRED.md#window-size-and-scrolling) explains
resizing and maximizing.

## Debug from an ordinary source editor

The active code pane has a bottom row of commands: **Run** and **Debug**,
then **Pause** and **Stop** while its admitted target runs, or **Continue**,
**Into**, **Over**, **Stop** and **Watch** at a retained stop.
The same native Dis or movie debugger processes these commands. Launches
use the editor generation and flush unsaved source through the existing
build path; step actions require the matching compiled source.
Use the line-number gutter for points and right-click a visible variable
in the stopped source to add it to Watch. Open Watch for existing values,
frames, incoming/outgoing references and graph controls. The footer does
not attach an unrelated editor to the local task or movie. The existing
global controls are available for session owners with unavailable or edited
source. Source breakpoints still require a launched/attached debugger.

## Indexing and latency

The [source index](as2/desktop-paired-editor-symbol-index.as) uses the current buffer, with scope boundaries and types from declaration annotations and common constructors. It looks for quoted includes beside the containing file and uses the workspace root for named AS imports and unnamed buffers. For Limbo it then checks `/include/limbo` and the compiler's embedded interfaces, exposed read-only at `/ide-assets/limbo-sdk`. Unavailable includes leave local declarations and other includes available, including while the directive is being typed. The catalogue combines IDE signatures with installed AVM1 declarations, bundled Limbo interfaces and AS3 reference declarations. **Build** provides the full compiler diagnostics supported by each language frontend. [Include processing](as2/desktop-paired-editor-symbol-source.as) · [Compiler SDK](../disVM/runtime/compiler_sdk.c) · [Catalogue builder](build_editor_catalog.py) · [AVM1 snapshot](../flashVM/src/styxrpc/player_catalog.cpp)

The [input worker](as2/desktop-paired-editor-worker.as) publishes text and caret before starting [delayed coloring](as2/desktop-paired-editor-analysis.as) and indexing in separate native AS tasks. The display owner checks revision and viewport before applying a result. The terminal keeps the current command line in its own TextField so typing leaves the wrapped output layout intact. A MovieClip source window uses cached native drag planes. Motion translates the cached content and release commits the final position.

The source worker supplies the syntax language with each view, including
compact selection replies and the snapshot used to confirm a close. The
MovieClip source window uses that snapshot during confirmation and after
Keep Editing. [Close regression](tests/check_clip_close.py)

If an editor worker exits during source synchronization, the desktop releases
the waiting command. Close still asks for explicit discard if a local revision
could not be transferred. Cancel keeps the pane visible. Source commands such as
Build require a current snapshot. [Close regression](tests/check_editor_close.py) ·
[Synchronization](as2/desktop-paired-editor-sync.as)

[Code tools regression](tests/check_code_tools.py) opens actual paired windows for all six suffixes. The [reference regression](tests/check_reference_help.py) checks link clicks, code copying and SQLite history across two player processes. The [SDL editor fixture](tests/paired-sdl-editor.inc) exercises editing while DisVM is suspended. [Coco/R for ActionScript](../tools/coco-r-as/README.md) provides the standalone parser generator and a working attributed-grammar example.

Open **Tags**, **Files**, **Find**, or **Edits** directly on the right of a named source editor. The project list comes from the last successful build. Edits show changed lines in open drafts and retained saves, including edits whose tabs are closed. Discarding a draft removes its unsaved lines.

Selecting a sibling source tab reuses the visible desktop. The drawing follows the selected authored source after the editor selection is presented.

During native capture, the editor exports only glyphs and decorations from
rows that can reach the viewport. The AGG renderer retains the pixel coverage
of disjoint rows for pixel-aligned clips. An integer translation or a color
change can reuse the same coverage. For an edit, coverage from identical rows
can be reused even when the field's layout has been rebuilt. Layer composition
keeps the original paint order. Large batches of missing rows and independent
desktop panes can use native workers in render-jobs builds.

The foreground cache keeps up to 256 coverage entries and 8 MiB per FlashVM
context. A separate native worker prepares up to three neighboring viewports
in each direction for eligible plain and syntax-colored multiline text. It
keeps those masks in a separate cache with the same bounds. Crossing a
viewport boundary submits the newly exposed pages on the moving axis.
Foreground rendering promotes an exact mask when it is available.

The current TextField admits up to 4,096 Unicode scalars. The AS2 editor
projects a separate document buffer into this field. The AS3 editor still
needs a document-backed viewport for larger buffers. [Row renderer](../flashVM/src/render/movie_raster_text_rows.inc) ·
[Capture and pixel regression](../flashVM/tests/raster_text_rows_probe.inc)
