# Independent SWF widgets

[Русский](README.ru.md) · [IDE](../README.md) · [Linux file window](../../flashVM/doc/LINUX_SWF_FILE_WINDOW.md)

## Architecture

Each movie has its own SWF 9 document class and includes the required ActionScript definitions from the IDE. Build-time packaging uses the existing ASC fixture compiler and produces ordinary SWF files. No IDE process, DisVM process, Python runtime or GTK is needed to launch the resulting standalone examples. For embedding, use the same source definitions inside a movie or an explicit module adapter; a general binary widget ABI and independent DisVM channels are still pending.

| Movie | Reused implementation | Current operation |
| --- | --- | --- |
| FileWindow | [WorkspaceDialog](../as3/WorkspaceDialog.as3), [ToolbarButton](../as3/ToolbarButton.as3), [DesktopSkin](../as3/DesktopSkin.as3) | Trusted host file list, path entry and selection. Requires the private host adapter. |
| [ListView](ListView.as) | ToolbarButton, DesktopSkin | Up to ten labels, index selection and change event. |
| [CodeEditor](CodeEditor.as) | [WorkspaceSource](../as3/WorkspaceSource.as3) style batches | Editable text, local limited lexical colors and revision-checked external style ranges. |
| [VectorEditor](VectorEditor.as) | [VectorPath](../as3/VectorPath.as3), [VectorDrawing](../as3/VectorDrawing.as3) | Pen anchors, handles, and committed editable path data. |
| [SvgView](SvgView.as) | [TutorialPicture](../as3/TutorialPicture.as3), VectorDrawing | Paint local SVG projections prepared by the existing IDE build tool. |
| [MarkdownView](MarkdownView.as) | [HelpArticle](../as3/HelpArticle.as3), [HelpMarkdown](../as3/HelpMarkdown.as3), TutorialPicture | Styled text, bounded pages, local anchors and one embedded figure. |

## Building and starting

The repository includes [ready SWF files](movies) and their [SHA-256 manifest](movies/SHA256SUMS). Launch a standalone example directly, or rebuild it using the steps below. FileWindow.swf is the trusted movie supplied to the Linux host and requires that adapter.

Build the FONTS-enabled desktop player as described in the [file window guide](../../flashVM/doc/LINUX_SWF_FILE_WINDOW.md). Use the pinned ASC checkout from the existing SWF10 tests (ruffle-rs/ruffle at 02ba23c03a2c777d05ccc74af0cd5d733a23aebd). From the repository root:

```sh
python3 ide/widgets/build.py --ruffle ruffle-asc --output build-widgets
build-desktop/frontend/flashvm_player --jit build-widgets/MarkdownView.swf
build-desktop/frontend/flashvm_player --no-jit build-widgets/VectorEditor.swf
```

The [builder](build.py) accepts --only to select a document class, --markdown, --svg, --image-key (the matching Markdown image reference), --listing and --code to package local example data. The SVG converter accepts its documented absolute M/L/Q/C/Z paths and flat text/paint subset, with bounded dimensions and rows. It is not a general SVG parser. Markdown uses its existing article subset, no external URL navigation or implicit file access.

## Widget contracts and exercises

- ListView.show(names) replaces a page of up to ten labels. It returns false for a larger page. Click a row and inspect selected (zero based, -1 for no selection) on change.
- CodeEditor.draft() returns the current text. CodeEditor.apply(snapshot, wire) accepts a matching draft and up to 4096 records of 17 ASCII characters each. Each record has a style digit 2–5 followed by two eight-digit hexadecimal UTF-16 boundaries (inclusive start, exclusive end). A stale snapshot or malformed range returns false. Edit the included sample and inspect the local keyword/comment/string/number colors. The small lexer handles ASCII words and simple strings/comments, not full ActionScript or Limbo syntax. The full analyzer remains the existing IDE service.
- VectorEditor.path is the latest committed contour. Click to set anchors; drag to set outgoing handles. Click the first anchor again to close, Enter to finish an open path, or Escape to cancel the draft. A committed path dispatches change. The viewer/editor currently handles a pen and contours; scene timelines, layers, selection, undo, fills and import/export services remain attached to the full IDE.
- SvgView.show(rows) accepts the bounded serialized drawing and returns the rendered height. The rows contain the dimensions followed by path or text records produced by the IDE converter. Build it with your own supported local SVG to inspect the projection.
- MarkdownView.open(text) replaces the article. Its navigation buttons move between pages or scroll the article. Try headings, list items, a fenced code block and an embedded SVG from the sample tutorial. Only the matching packaged figure and local anchors are resolved.
- FileWindow is a special trusted system movie. Build it separately using its guide; do not treat it as an unrestricted file API inside application movies.

## Verification

Run the paired player modes with a dedicated X11 display. The test script checks raster colors, actual pointer and keyboard input, frames and native execution counts. The standalone widgets are first-stage ports; binary embedding and reuse inside the running paired IDE, full SVG import, the full DisVM analysis and geometry services, mobile and Wayland remain separate acceptance tasks.

```sh
xvfb-run -a bash -c 'export FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY="$DISPLAY"; python3 ide/widgets/check.py --player build-desktop/frontend/flashvm_player --movies build-widgets'
```
