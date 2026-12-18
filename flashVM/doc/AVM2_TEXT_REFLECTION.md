# AS3 text, focus and class lookup

[Русский](AVM2_TEXT_REFLECTION.ru.md) · [SWF 9 completion plan](SWF9_COMPLETION.md)

`new TextField()` creates a display leaf of size 100×100 pixels. Add it with
`addChild`. FlashVM reuses its native text state, layout and painting from
authored text fields. Use a font-enabled raster profile and a registered host
font to reproduce glyphs. [Text implementation](../src/avm2/text_field.cpp) ·
[Authored text](SWF_AUTHORED_TEXT.md)

| API | Behaviour |
| --- | --- |
| Text content and edit indices | `text`, `htmlText`, `appendText`, `replaceText` and `length` use the shared text engine. Script offsets are UTF-16 code units. |
| Visual lines | `numLines`, `getLineText`, `getLineLength` and `getLineOffset` follow the native layout, including word wrapping. Line strings and lengths include the line delimiter when present. `getLineIndexOfChar` takes a UTF-16 index and returns `-1` outside the text. An invalid line number raises `RangeError #2006`. |
| Paragraphs | `getFirstCharInParagraph(charIndex:int):int` returns the paragraph's first UTF-16 index. `getParagraphLength(charIndex:int):int` counts UTF-16 units including the delimiter. Both accept the end of the string and return `-1` outside that range. At the end, the length includes one extra unit. Word wrapping and password masking use the same underlying paragraph boundaries. |
| Line metrics and point lookup | `getLineMetrics(lineIndex:int):TextLineMetrics` returns an independent snapshot in pixels. Height includes leading. The horizontal position includes alignment, margins, indent, the gutter and horizontal scroll. An invalid line number raises `RangeError #2006`. `getLineIndexAtPoint(x:Number, y:Number):int` uses field-local pixels and the scrolled viewport. Leading belongs to the preceding line, space below the text maps to the last line inside the viewport, and a point outside the inner field returns `-1`. |
| Appearance and layout | `textColor`, background and border flags/colors, `wordWrap`, `multiline`, `autoSize`, `textWidth`, `textHeight` and scroll positions map to native fields. HTML and font selection have the limits of the native text engine. |
| Formatting | `new TextFormat(...)`, `defaultTextFormat`, `getTextFormat(beginIndex, endIndex)` and `setTextFormat(format, beginIndex, endIndex)` use managed style objects. With both indices omitted, the range covers the text. |
| Input | `TextFieldType.INPUT`, `displayAsPassword`, `maxChars`, `restrict` and `selectable` use the existing TextField controls. Styling classes and advanced text events remain open. |
| Selection | `setSelection(beginIndex:int, endIndex:int):void` sets a range using UTF-16 offsets clamped to the field's text. An offset inside a surrogate pair uses the preceding character boundary. `selectionBeginIndex` and `selectionEndIndex` return the ordered endpoints. `caretIndex` returns the second endpoint. The three properties are read-only. Focus changes preserve the range and hide or restore its preview. |
| Selection editing | `replaceSelectedText(value:String):void` replaces the selected range with literal text and collapses the range at its end. An empty string deletes the range. A collapsed selection inserts at the caret. In an unfocused field the edit updates the range without drawing a caret. |
| Selection without focus | `alwaysShowSelection:Boolean` defaults to `false`. Set it to `true` to keep a nonempty selection visible in gray when the field loses focus. The inactive field draws no caret. |
| Selected text | `selectedText:String` reads a copy of the selected plain text in either selection direction, including when password masking is enabled. A collapsed selection returns an empty string. |
| Mouse wheel | `mouseWheelEnabled:Boolean` defaults to `true`. A wheel transition targets the field's transformed rectangle. It delivers `MOUSE_WHEEL`, then changes `scrollV` if enabled and possible. A committed offset change dispatches `Event.SCROLL` on the field. |

`TextFormatAlign` supplies `LEFT`, `CENTER`, `RIGHT` and `JUSTIFY` for
`TextFormat.align`. `FontStyle` supplies `REGULAR`, `BOLD`, `ITALIC` and
`BOLD_ITALIC`, and `FontType` supplies `DEVICE` and `EMBEDDED`. These string
constants are read-only and can be read through a computed public property
name. `getDefinitionByName` returns the same built-in class object used by
a static import. [Text option bindings](../src/avm2/text_field.cpp) ·
[Source-built text test](../tests/fixtures/avm2/demo/TextMovie.as)


### TextFormat properties

`TextFormat` stores its style values independently of installed fonts.
Dimensions such as `size`, `leading` and margins round ties to even.
`color` uses a signed 32-bit value and `letterSpacing` retains its numeric
fraction. `tabStops` copies the input positions and returns a fresh
array on each read. Assigning null clears a position list or a nullable
style value.

`display` starts as `block` and accepts `block`, `inline` and `none`.
An unrecognized string sets its stored value to null. Passing null or
undefined raises `TypeError #2007`. An unrecognized `align` string
raises `ArgumentError #2008`. `TextField.defaultTextFormat` reads and applies
the normalized style values through the shared text implementation.
[Property implementation](../src/avm2/text_format.cpp) ·
[Property fixture](../tests/fixtures/avm2/demo/Player9TextFormatMovie.as) ·
[TextField fixture](../tests/fixtures/avm2/demo/TextCharactersMovie.as)

### StyleSheet values

`StyleSheet.setStyle()` copies the supplied properties under a case-insensitive
selector. Passing null stores an empty style under that selector. A lookup
returns a fresh object, including for an absent selector, and `clear()` removes
all selectors. A null selector raises TypeError #1009.

`StyleSheet.transform()` converts a style object into an independent
TextFormat. The conversion covers RGB colors, font fallbacks, sizes,
emphasis, decoration, spacing, paragraph alignment and display. For example,
`fontFamily: "sans-serif, Arial"` produces `font: "_sans,Arial"`.
An invalid alignment raises ArgumentError #2008. The stylesheet fixture
checks the object values, and applications can apply the resulting TextFormat
through the text field's existing format methods.
[Implementation](../src/avm2/library_style_format.inc) ·
[Fixture](../tests/fixtures/avm2/demo/Player9ServicesMovie.as)

Assign a `StyleSheet` to an AS3 field before setting `htmlText`. Tag
selectors and classes supply inline formatting, including color, size,
font, weight, emphasis, underline and kerning. Nested spans inherit their
outer formatting, and a class overrides the same property from a tag.
Assign null to detach the stylesheet when parsing the next string.
[Stylesheet application](../src/standard/text_html_stylesheet.inc)

### Text runs and rendering preferences

`getRawText()` reads the text after markup parsing. `getTextRuns(begin, end)`
returns new TextRun objects with a TextFormat and exclusive end offsets.
The requested range uses UTF-16 indices, including positions between the
two code units of a supplementary character. The indices are clipped to
that range while the character's formatting follows its complete glyph.

`antiAliasType`, `gridFitType`, `sharpness`, `thickness` and
`useRichTextClipboard` retain field-level options. Sharpness is bounded to
−400 through 400, and thickness to −200 through 200. This version verifies
the property values. Flash-specific raster effects and transfer of rich
text to the system clipboard remain open.
[Options](../src/avm2/text_field_options.inc) · [Runs](../src/avm2/text_runs.inc) ·
[Fixture](../tests/fixtures/avm2/demo/Player9TextOptionsMovie.as)

### FlashRichText interchange

`getXMLText(begin, end)` exports a half-open UTF-16 range and its effective
formats as FlashRichText version 1. Omitting both limits exports the field.
`insertXMLText(begin, end, xml)` checks the root and all text runs before
replacing the range. The native layout applies imported family, size, RGB,
bold, italic and underline while retaining the surrounding spans. A malformed
document raises Error #2138. Paragraph-level attributes, links and inline
images remain open for import.
[Export](../src/avm2/text_rich_xml.inc) · [Import](../src/avm2/text_rich_xml_import.inc) ·
[Fixture](../tests/fixtures/avm2/demo/Player9TextOptionsMovie.as)

### Character geometry

Since v0.2236, `getCharBoundaries(index)` returns a new Rectangle in
scrolled field-local coordinates. The rectangle covers the cluster advance
and the line body. Indices use UTF-16, so surrogate halves and characters
in one cluster share a cell. An out-of-range index or a delimiter without
a glyph returns `null`. `getCharIndexAtPoint(x, y)` searches the visible
viewport and returns the first UTF-16 index of the hit cluster, or −1.
Pixel bounds depend on the font and layout. CRLF counts as one paragraph
delimiter.
[Implementation](../src/standard/text_character_queries.inc) ·
[Flex movie](../tests/fixtures/avm2/demo/TextCharactersMovie.as)

### Paragraph markup and reference playback

Multiline AVM2 fields insert carriage returns for `<br>` and at paragraph
and list item ends. Single-line fields suppress these generated breaks.
Literal text in the markup retains its paragraph boundaries. The native
layout and paragraph queries read the same resulting string.
[Markup parser](../src/standard/text_html.cpp) ·
[Paragraph queries](../src/standard/text_line_queries.inc)

Compile the pinned `edittext_paragraph_methods/Test.as` source for SWF 9
with Flex and the Player 9 `playerglobal.swc`. Keep the expected trace
from the same revision. The test binary accepts a TrueType font, the
compiled movie and that trace in this order.
[Pinned source and trace](https://github.com/ruffle-rs/ruffle/tree/a10a49fed1b75ad1bac00fc56726f44746950eb1/tests/tests/swfs/avm2/edittext_paragraph_methods)

```sh
build/text/flashvm_tests_avm2_text --reference flashVM/tests/fixtures/geometry.ttf \
  /path/to/paragraphs-swf9.swf /path/to/edittext_paragraph_methods/output.txt
```

### Image positions in HTML text

In AVM2 `htmlText`, an `<img>` with a `src` attribute occupies one UTF-16
position in `text`. That position contains a space with a font size of 2.
It survives `condenseWhite` and appears for unnamed images as well.
`getImageReference(id)` continues to return the display object or Loader
for the first matching named source. Assigning `text` removes the markup
and its named references.

A multiline wrapping field uses `width`, `height`, `align`, `hspace` and
`vspace` to place each image and set the available width of nearby lines.
When dimensions are omitted, embedded symbols use their authored bounds.
External content uses the LoaderInfo dimensions and triggers a new layout
when they arrive. The renderer clips the images to the field viewport.
The paired Flex builds check glyph positions, the visible pixels of embedded
and loaded symbols, clipping, relayout and plain-text replacement in both
AVM2 engines. [Markup parser](../src/standard/text_html.cpp) · [Layout fixture](../tests/fixtures/avm2/demo/MarkupLayoutMovie.as) · [Pixel checks](../tests/reference/player9_markup_layout.inc) · [Independent image markup traces](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/html_text_img_parsing)

### Embedded Font

Instantiate a subclass of `flash.text.Font` linked to DefineFont2 or
DefineFont3 through SymbolClass. Its read-only `fontName`, `fontStyle` and
`fontType` describe the authored family, variant and `embedded` type. An
unlinked `new Font()` returns `null` for the three getters.

| API | Behaviour |
| --- | --- |
| `font.hasGlyphs(text:String):Boolean` | Tests the outline's character map. A linked font accepts the empty string and returns false when a character is absent, including outside the Basic Multilingual Plane. |
| `Font.enumerateFonts(includeDeviceFonts:Boolean = false):Array` | Returns Font views of outlines with layout in the calling movie and explicitly registered outlines in the context. Sorts by family with ASCII case folding. Device discovery remains open, so either flag value returns the available embedded faces. |
| `Font.registerFont(font:Class):void` | Registers the linked outline once in the current VM context. An invalid class raises `ArgumentError` #1508. The outline stays available after unload. A script-created TextField using `embedFonts` can select that family and variant with `TextFormat`. |

The renderer first looks for the exact family and variant in the field's
movie catalog. It then searches explicit registrations in that context.
Playback needs the text/font profile for glyph pixels. The loader test
renders a registered glyph after the source domain has been collected.
[Font implementation](../src/avm2/font.cpp) ·
[Build the test](../tests/fixtures/avm2/README.md#embedded-fonts)

Assigning an attached interactive object to `Stage.focus` sends bubbling
`FocusEvent.FOCUS_OUT` to the old target and `FOCUS_IN` to the new one.
`relatedObject` carries the other endpoint or `null`. Setting the same
object preserves focus without redispatch. Reentry preserves a focus change
made by a handler. Automatic tab and pointer focus policy remains open.
[Stage](../src/avm2/stage.cpp) · [Focus events](../src/avm2/input_events.cpp)

| `flash.utils` function | Behaviour |
| --- | --- |
| `getDefinitionByName(name)` | Finds a public visible class in the active domain by `package.Name` or `package::Name`, using its existing class identity. Resolves lazy script initialization as needed. An absent definition raises `ReferenceError` #1065. |
| `getQualifiedClassName(value)` | Returns the authored class name for an instance or class token. Native names include `flash.geom::Transform` and the `flashvm` extension types Channel, Mutex, Table, Ref, Async, Task and TaskResult. |
| `getQualifiedSuperclassName(value)` | Returns the direct authored or supported native base name. Returns `null` at the root. |

Lookup covers the active movie domain and registered built-in classes.
`Math`, `flash.utils::Endian`, `flash.display::GradientType` and
`flash.filters::BitmapFilterQuality` resolve to the same class objects as
static references. [Built-in class bindings](../src/avm2/loader_values.cpp)
Typed `Class` storage, `is Class` and `as Class` recognize authored class
objects, built-in classes and installed extension classes.
[Class type implementation](../src/avm2/types.cpp)

Cross-domain lookup, package function and global lookup, full Player 9 native
metadata and `describeType` remain open.
[Reflection implementation](../src/avm2/reflection.cpp) ·
[Build the text and input tests](../tests/fixtures/avm2/README.md)
