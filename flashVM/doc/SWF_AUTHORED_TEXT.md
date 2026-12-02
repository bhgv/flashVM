# Authored SWF text

[Русский](SWF_AUTHORED_TEXT.ru.md) · [SWF compatibility](SWF8_ROADMAP.md) · [TextField and TextFormat](STANDARD_TEXT.md)

FlashVM uses positioned outlines from `DefineText` and `DefineText2` for labels
authored directly on a Flash timeline. The importer validates font offset tables,
glyph indices, paths and work bounds before publishing the root. It expands runs
using the text matrix, font resolution, offsets, advances and RGB or RGBA color.
`DefineFont`, `DefineFont2` and `DefineFont3` share the shape geometry path.
The resulting fills take part in normal placement, transforms and captured
raster replay. Embedded outlines render without a registered system font.

Font information, alignment zones and `CSMTextSettings` are validated during
import. The vector renderer uses the outlines with ordinary coverage. Advanced
CSM antialiasing and font hinting remain open.

`DefineEditText` supports plain read-only device-font templates. On placement a
named instance becomes a native TextField. ActionScript can read and write its
`text`. The template supplies its rectangle, initial text and color, font size,
line wrapping, margins, indent, leading and autosize options. The context must
provide a registered device font. FlashVM uses the requested registered family or
the context's default. [Host font registration](STANDARD_TEXT.md)

Embedded-font text fields, variable bindings, interactive input, password and
border rendering, HTML, and nonopaque authoring colors remain outside this
profile. The importer returns UNSUPPORTED for those fields. Text in historical
local encodings still needs decoding. The host can inspect the movie version
with the ordinary SWF interface.

The [static-text regression](../tests/swf_static_text.cpp) imports independent
SWF 2, 3 and 8 records, checks the glyph colors, fractional positions and
advances, and compares direct rendering with raster replay. The
[device-field regression](../tests/swf_edit_text.cpp) checks the named instance,
source geometry, actual font contours and ActionScript text replacement.
