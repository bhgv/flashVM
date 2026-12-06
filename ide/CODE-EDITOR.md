# DesktopIDE source editor

[Русский](CODE-EDITOR.ru.md) · [Paired desktop](DESKTOP-PAIRED.md)

DesktopIDE selects the language from the source path. `.b` and `.bs` use Limbo, `.as` uses AS2, and `.as1`, `.as2` and `.as3` select their named dialect. The same source tools are available in the AS2 drafts attached to SVG frames and MovieClips.

## Navigate and enter code

The **Tags** tab groups declarations by their enclosing function, class, ADT or module. Color identifies the kind, and the number at the right is the source line. Click the expansion marker to toggle a group. Double-click a tag to place the caret at its definition.

The **Built-ins** tab, labeled **API** in narrow windows, lists standard types, functions, modules and their members for the current language. Click a record to select it. Right-click or hold a finger on a record to open **Help**, which shows the qualified name, signature and documentation. Double-click to insert its name at the caret.

Completion opens after a brief pause in typing. **Ctrl+Space** requests it explicitly. Rows show the name, declaration kind and origin. Arrow keys, Page Up, Page Down, the wheel and the scrollbar navigate the list. Enter, Tab or a click applies a row. Escape closes the list. Completion replaces the current name prefix and preserves an existing member qualifier such as `sys->`.

Scroll with a vertical or horizontal thumb, a track click, or the wheel. Hold Shift to scroll horizontally with the wheel. The [window controls guide](DESKTOP-PAIRED.md#window-size-and-scrolling) explains resizing and maximizing.

## Indexing and latency

The [source index](as/desktop-paired-editor-symbol-index.as) uses the current buffer, with scope boundaries and types from declaration annotations and common constructors. It follows quoted includes relative to the containing file and named AS imports under the workspace root. Missing includes leave local declarations available. The [standard catalog](build_editor_catalog.py) uses the existing IDE reference and bundled Limbo interfaces. Live analysis tolerates unfinished code. **Build** provides the full compiler diagnostics supported by each language frontend.

The [input worker](as/desktop-paired-editor-worker.as) publishes text and caret before starting [delayed coloring](as/desktop-paired-editor-analysis.as) and indexing in separate native AS tasks. The display owner checks revision and viewport before applying a result. The terminal keeps the current command line in its own TextField so typing leaves the wrapped output layout intact. A MovieClip source window uses cached native drag planes. Motion translates the cached content and release commits the final position.

[Code tools regression](tests/check_code_tools.py) opens actual paired windows for all six suffixes. The [SDL editor fixture](tests/paired-sdl-editor.inc) exercises editing while DisVM is suspended. [Coco/R for ActionScript](../tools/coco-r-as/README.md) provides the standalone parser generator and a working attributed-grammar example.
