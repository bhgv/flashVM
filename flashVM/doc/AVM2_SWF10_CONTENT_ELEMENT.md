# SWF 10 · ContentElement, TextElement and GraphicElement

[Русский](AVM2_SWF10_CONTENT_ELEMENT.ru.md) · [Runnable AS3 example](../examples/actionscript/swf10_content_element/README.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.md) · [FTE options](AVM2_SWF10_TEXT_OPTIONS.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [FontMetrics](AVM2_SWF10_FONT_METRICS.md)

A FTE content leaf describes one run of text or an inline object before composing a paragraph. Unlike TextField, the leaf is not itself a display-list node. Create a TextElement or GraphicElement; construction of the abstract ContentElement raises ArgumentError. Both implement the ContentElement reference type and can be stored in a Vector.<ContentElement>. These classes and the typed vector are admitted in SWF 10 and later, not SWF 9.

```actionscript
import flash.text.engine.ContentElement;
import flash.text.engine.ElementFormat;
import flash.text.engine.TextElement;

var style:ElementFormat = new ElementFormat(null, 18);
var run:TextElement = new TextElement("Hello", style);
run.replaceText(0, 5, "Привет");
var content:ContentElement = run;
trace(content.text, style.locked);
```

## Constructor contracts

```actionscript
TextElement(text:String = null, elementFormat:ElementFormat = null,
    eventMirror:EventDispatcher = null, textRotation:String = "rotate0")
GraphicElement(graphic:DisplayObject = null, elementWidth:Number = 15,
    elementHeight:Number = 15, elementFormat:ElementFormat = null,
    eventMirror:EventDispatcher = null, textRotation:String = "rotate0")
```

A successful constructor or assignment of `elementFormat` locks the supplied style, with no copy. Null is allowed. Replacing a style does not unlock the original. Construction checks all converted arguments before publishing the object or locking the style. A wrong typed assignment raises TypeError 1034; an invalid rotation raises ArgumentError 2008. Too many constructor arguments raise ArgumentError 1063.

## ContentElement properties

| Property | Access | Initial value / semantics |
| --- | --- | --- |
| elementFormat:ElementFormat | read/write | null; retained and locked when attached |
| eventMirror:EventDispatcher | read/write | null; retained receiver, event delivery needs TextLine |
| textRotation:String | read/write | rotate0; rotate90, rotate180, rotate270 also accepted, auto rejected |
| userData:* | read/write | null; arbitrary retained managed value |
| rawText:String | read | counted source, including graphic markers; null for an uninitialized text leaf |
| text:String | read | visible source with U+FDEF removed; setter on TextElement only |
| groupElement:GroupElement | read | direct parent group or null |
| textBlock:TextBlock | read | [owning block](AVM2_SWF10_TEXT_BLOCK.md) or null for a detached leaf |
| textBlockBeginIndex:int | read | live UTF-16 index or -1 for a detached leaf |

The fixed constant `ContentElement.GRAPHIC_ELEMENT:uint = 0xFDEF` marks the graphic's logical location. Fixed properties and `replaceText` are non-enumerable. Writes to read-only fields reject with ReferenceError 1074. Unknown fields reject with ReferenceError 1056. The native marker is a single UTF-16 unit, even if the graphic is null. A null TextElement string remains null until edited.

## TextElement.replaceText(beginIndex:int, endIndex:int, newText:String):void

The method edits the half-open interval [beginIndex, endIndex) in the current visible text. Offsets count UTF-16 units, not UTF-8 bytes, graphemes or glyphs. Equal indices insert, null replacement deletes, end equal to the current length is allowed. The old text is unchanged if range validation, native work accounting or allocation fails. RangeError 2006 is raised for negative, reversed or out-of-range indices. An edit spanning a surrogate pair may replace either unit; NUL and lone surrogate units are preserved. Literal U+FDEF is a reserved marker and is removed when reading visible text; this version replaces against that visible string.

## GraphicElement properties

`graphic:DisplayObject` retains the image or display object and accepts null. `elementWidth:Number` and `elementHeight:Number` record independent reserved dimensions in pixels. Both initially equal 15. Changing these fields neither rescales nor reparents the object. No TextLine is created yet, so the setter does not attach it to a line or dispatch mirror events. Numeric dimension validation for line creation is not implemented.

## Shared native text helpers

The [internal C90 header](../src/avm2/content_text.h) defines [fvm_fte_replace_text](../src/avm2/content_text.h#L27), [fvm_fte_visible_text](../src/avm2/content_text.h#L35) and the graphic marker. The [implementation](../src/avm2/content_text.cpp) uses counted [`fvm_value_get_utf16`](../include/flashvm/value.h#L80) and [`fvm_value_string_utf16`](../include/flashvm/value.h#L73), a native work budget and a staged buffer. The context owner must call these helpers with rooted values; no host callbacks, thread switching or file access. Successful result is context-owned (or borrows the unchanged rooted raw value in the visible-text helper). Invalid operands/ranges return [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); an exhausted work budget or other native failure returns [FVM_ERROR](../include/flashvm/flashvm.h#L45); allocation failure returns [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). A failed operation does not publish `out`. No new public ABI version is claimed.

The [managed native records](../src/avm2/content_element.cpp) retain styles, event mirrors, graphic objects and user data in GC-visible slots. Both interpreter and JIT reach the same native handlers. The [C90 test](../tests/avm2_content_text.c) covers exact code units, roots, failed ranges and work exhaustion. A [two-tick SWF fixture](../tests/fixtures/avm2/swf10_content_element_gc/ContentElementGCMovie.as) checks retention with a typed vector as owner.

## Limitations and references

GroupElement and FontMetrics are implemented in the linked chapters. [Native TextLine](AVM2_SWF10_TEXT_LINE.md) now supports a single formatted TextElement with actual contours; mixed content, event mirroring and advanced shaping remain open. Historical Adobe behavior for literal marker/null strings, exact error numbers and exceptional argument order has not been compared against an installed Player. The published tests verify the described FlashVM contract. API signatures were checked against the public [ContentElement reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/ContentElement.html), [TextElement reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextElement.html) and [GraphicElement reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/GraphicElement.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_replace_text` | function | [src/avm2/content_text.cpp:59](../src/avm2/content_text.cpp#L59) |
| `fvm_fte_visible_text` | function | [src/avm2/content_text.cpp:136](../src/avm2/content_text.cpp#L136) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_value_get_utf16` | function | [include/flashvm/value.h:80](../include/flashvm/value.h#L80) |
| `fvm_value_string_utf16` | function | [include/flashvm/value.h:73](../include/flashvm/value.h#L73) |
<!-- source-links:end -->
