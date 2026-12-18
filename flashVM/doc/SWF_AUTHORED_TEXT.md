# Authored SWF text

[Русский](SWF_AUTHORED_TEXT.ru.md) · [SWF compatibility](SWF8_ROADMAP.md) · [TextField and TextFormat](STANDARD_TEXT.md)

FlashVM uses positioned outlines from `DefineText` and `DefineText2` for labels
authored directly on a Flash timeline. The importer validates font offset tables,
glyph indices, paths and work bounds before publishing the root. It expands runs
using the text matrix, font resolution, offsets, advances and RGB or RGBA color.
`DefineFont`, `DefineFont2` and `DefineFont3` share the shape geometry path.
The resulting fills take part in normal placement, transforms and captured
raster replay. Embedded outlines render without a registered system font.

`DisplayObjectContainer.textSnapshot` captures the authored text and its
transforms. `getTextRunInfo(begin, end)` returns one independent record
per glyph in an inclusive, clamped range. A record includes the font,
height, color, index within the source run, selection flag and stage matrix.
Fonts with authored layout bounds also provide four corners, which
`hitTestTextNearPos(x, y, maxDistance)` uses to find the nearest character.
An unmatched query returns −1. Later display transforms affect new snapshots.
Use `setSelected` to highlight live authored glyphs and `setSelectColor`
to set their RGB background. The overlay follows the live transform.
Snapshot queries keep using the geometry captured at creation.
[Snapshot queries](../src/avm2/text_snapshot_metrics.cpp) ·
[Authored fixture](../tests/fixtures/avm2/demo/insert_player9_text.py)

Font information, alignment zones and `CSMTextSettings` are validated during
import. The vector renderer uses the outlines with ordinary coverage. Advanced
CSM antialiasing and font hinting remain open.

`DefineEditText` instantiates a native TextField for both read-only and editable
templates. It retains geometry, color and alpha, wrapping, margins,
indent, leading, autosize, the border and the maximum input length. A variable
name binds the field to an AVM1 slot in the containing timeline or its named
target. Script assignments are read before text access and drawing. Edits write
back to the same slot.

Input fields can obtain focus and select text through the scene pointer.
Keyboard input edits whole Unicode scalars, with selection and caret positions
expressed in UTF-16 units. `Selection` in SWF 6–8 can focus an attached input
field, set and read the selection and query the caret. The SDL host feeds
committed UTF-8 through the same C input interface as embedders.
[Text input API](INPUT_TEXT.md) · [Selection](SELECTION.md)

`TextField.getDepth()` returns the attached field's display-list depth.
`removeTextField()` removes a field created with `MovieClip.createTextField()`
at a nonnegative depth from its parent and frees that depth.
After removal a retained field reference has no attached depth.
[TextField methods](../src/standard/text.cpp) ·
[Scene detachment](../src/standard/movieclip_remove.cpp)

HTML supports nested font families, colors and sizes, `<b>`, `<i>` and `<u>`,
paragraphs, line breaks and named or numeric entities. `htmlText` retains the
uncondensed source until an edit. Edits preserve these spans in the regenerated
markup. `getTextFormat()` and its UTF-16 range overloads report each effective
property. Each property reads as
`null` if it differs within the requested range.

`setTextFormat(index, format)` updates one UTF-16 position, and
`setTextFormat(beginIndex, endIndex, format)` updates the half-open range
ending before `endIndex`. Partial ranges accept `color` and `underline`.
Unset properties retain their existing values. A false underline can remove
the decoration in the selected span even if the rest of the field is
underlined. The ranges survive text edits and graph transfer. `replaceText`
uses the formatting at its starting position or the last character's format
when appending. Assigning `textColor` repaints the text and keeps its size and
underline ranges. A whole-field `setTextFormat` can replace the corresponding
HTML font family, size or variant throughout the text. Geometry and kerning writes over partial `TextFormat`
ranges remain open.

Use `<font size="24">` for an absolute size and `<font size="+3">` or
`<font size="-2">` to adjust the inherited size. Flash reads the decimal
integer prefix and clamps the result to 1–127 pixels. A sign at the start of the attribute value selects a relative size. In SWF 8 the
outer size follows `setNewTextFormat`; the SWF 7 profile uses the current size.
Use `<font face="Family">` to select a registered device family or a family
in the field's embedded font scope. Device runs use an available regular
outline if the requested variant is missing, then the field face if the
family is missing. Left-to-right and right-to-left runs can combine these
fonts and sizes at grapheme boundaries. The paragraph determines the
bidirectional order of each wrapped line. Shaping retains neighboring text
at a style change, including Arabic joining. With `wordWrap` the field breaks
at Unicode line boundaries or splits an overwide word between graphemes.
Explicit and empty lines are preserved. Metrics, `autoSize` and paths use
the positions on the shared baseline of each visual line.
Flash Player 7.0.19 and 8.0.22 previously matched the nested size, mixed
size and insertion tests. FlashVM tests also cover wrapped Hebrew and Arabic
joining across a font size change. Mixed paragraphs also honor first-line
indentation and tab stops measured from the left text inset. Justification
trims logical trailing spaces and spreads additional width among eligible
spaces after the last visual tab. This preserves the tab's endpoint even
when the paragraph order is right-to-left. Password masking uses the
uniform face layout.
[Mixed layout](../src/standard/text_sized_html.inc) ·
[Font spans and visual order](../src/capi/text_layout_faces.inc) ·
[Space distribution](../src/capi/text_layout_justify.inc) ·
[Formatting tests](../tests/textfield_sized_html.inc)

Set `html = true` to interpret a loaded field's `htmlText` as markup.
`condenseWhite` controls subsequent HTML assignments and defaults to `false`.
When enabled, sequential literal spaces, tabs and line breaks contract to one
space. Explicit tags and entities retain their breaks and spaces. The SWF 7
profile collapses each text node and drops standalone whitespace nodes.
The SWF 8 profile collapses across tags and drops line-leading whitespace.
The older and newer behaviors were observed on Flash Player 7.0.19.0 and
8.0.22.0 respectively. FlashVM's text layout uses LF for explicit HTML breaks.
Unchanged HTML-disabled fields read and write literal text through `htmlText`.

CSS, inline images and Flash's complete canonical HTML serialization remain
open. Historical local-encoding
conversion is pending.
[HTML parser](../src/standard/text_html.cpp) ·
[Portable HTML ranges](../src/standard/text_html_state.cpp) ·
[TextField rendering](../src/standard/movieclip_text_html.inc) ·
[Timeline and raster tests](../tests/swf_edit_text.cpp) ·
[Range transfer tests](../tests/textfield_underline_transfer.cpp)

Password fields shape an asterisk per Unicode scalar using the active device
font and preserve line breaks. Scripts read and edit the original text using
the ordinary UTF-16 selection indices. `TextField.restrict` filters committed
user input through ranges, inclusion/exclusion toggles and escaped literals.
Script assignments can set any supported text.

The context uses the requested registered device-font family or its default.
The SDL player registers a platform fallback when built with [`FONTS`](../cmake/BuildDefinitions.cmake#L15).
Set `FLASHVM_DEVICE_FONT` to a standalone font file to choose the fallback.
[Host font registration](STANDARD_TEXT.md)

## Embedded outlines in a TextField

With the authoring option to embed glyph outlines enabled, an authored
`DefineEditText` uses its referenced `DefineFont2` or `DefineFont3` face.
The [`FONTS`](../cmake/BuildDefinitions.cmake#L15) build lays out and draws the outlines without a host font
installation. The character map and advances control script-assigned text
as well as the initial value and user input. A missing glyph leaves no
outline. These faces stay private to their source and can coexist with
registered device fonts of the same family. Placement reports
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) in a build without
the dynamic text layout backend.

Put a named instance such as `caption` on a timeline with glyph outlines
embedded. A later frame can assign `caption.text = "A"` and read
`caption.textWidth` in pixels. The authored field starts with
`caption.embedFonts == true`. Set it to `false` to use the registered device
family or the context default. A failed switch retains the old layout.
Set it back to `true` to recover the authored face. The scene graph carries
the embedded source when transferred to another context.

## Choose an embedded family from ActionScript

Embed the face in the same SWF that owns the clip, then create the field
and apply a TextFormat referring to the embedded family:

```actionscript
this.createTextField("caption", 1, 0, 0, 180, 30);
this.caption.embedFonts = true;
var format = new TextFormat("Embedded fixture", 16);
format.kerning = true;
this.caption.setNewTextFormat(format);
this.caption.text = "AV";
```

In embedded mode a TextField resolves family and bold/italic settings
within its source SWF. Same-name faces in a separately loaded movie keep
their own glyphs and metrics. The scene graph carries this font scope.
Family lookup folds ASCII letter case, and an unavailable embedded family has
empty outlines. A script field in a movie containing an embedded font can
start without a registered device face. Its default family name in this
case is Times New Roman, or Times on macOS. It uses empty outlines in device
mode when its requested device family is unavailable. You can apply the
TextFormat before enabling `embedFonts`; switching modes resolves the
current and insertion formats again.

SWF 8 embedded outlines use signed pair adjustments within a shaping run
when the format's `kerning` flag is true. A uniform HTML `<font kerning="1">`
setting also enables pair adjustments for the current text. Advanced hinting
remains open.
[Outline encoder](../src/swf/outline_face.cpp) ·
[Placement](../src/standard/authored_text.cpp) ·
[Embedded-field test](../tests/swf_embedded_edit_text.cpp)

## Share embedded fonts across SWFs

Export a `DefineFont2` or `DefineFont3` face with `ExportAssets` in the source
SWF. In the consumer, `ImportAssets` and `ImportAssets2` bind the linkage name
to a local font ID. Authored `DefineText`, `DefineText2` and `DefineEditText`
can use that ID. Static text keeps the original glyph indices and each run's
color, position and advances. It can combine local and shared faces, including
faces re-exported by an intermediate library. A script field with
`embedFonts = true` can select the same face by family. The Flash 8 profile
also accepts the linkage name in `TextFormat.font` and preserves its spelling
when read back. Linkage lookup folds ASCII letter case like family lookup.
Flash Player 7.0.19 and 8.0.22 both used the imported contours for the authored
and scripted fields. The linkage-name selection was observed on 8.0.22.
Each player rendered the same two-glyph pixel mask with local and shared
fonts in the static-text probe.
Shared linkage requires fonts that FlashVM can convert to an editable face.
[Shared library resolution](../src/swf/movieclip_timeline.cpp) ·
[Font linkage lookup](../src/standard/text_embedded_font.cpp) ·
[Static shared text](../src/swf/text_resources.cpp) ·
[Static glyph regression](../tests/swf_static_text.cpp) ·
[Shared-font regression](../tests/swf_shared_font_tests.inc)

The [static-text regression](../tests/swf_static_text.cpp) imports independent
SWF 2, 3 and 8 records, checks the glyph colors, fractional positions and
advances, and compares direct rendering with raster replay. The device-field
regression checks an authored instance, font contours, two-way binding,
Unicode input and color spans after an edit and graph transfer.
[Device-field regression](../tests/swf_edit_text.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FONTS` | DEFS switch | [cmake/BuildDefinitions.cmake:15](../cmake/BuildDefinitions.cmake#L15) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
