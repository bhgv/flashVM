# SWF 10 · [FontDescription](AVM2_SWF10_FONT_DESCRIPTION.md) · DefineFont4 and flash.text.Font

[Русский](AVM2_SWF10_FONT4.ru.md) · [FontLookup.EMBEDDED_CFF](AVM2_SWF10_TEXT_OPTIONS.md) · [C API](FVM_SWF_FONT4_OPEN.md) · [Run the example](../examples/actionscript/swf10_font4/README.md)

An application can ask whether its embedded face covers a label without enumerating installed fonts. The loader accepts a top-level DefineFont4 (tag 91) from SWF 10 onward. The sample links dictionary ID 42 to the `ShapesFont` subclass through SymbolClass.

```actionscript
var face:Font = new ShapesFont();
Font.registerFont(ShapesFont);
trace(face.fontName, face.fontStyle, face.fontType);
trace(face.hasGlyphs("AБ"), face.hasGlyphs("Z"));
```

| AS3 member | Observed behavior in the example |
|---|---|
| `fontName`, `fontStyle` | Read the name and style bits from the tag. Both style bits yield `boldItalic`. |
| `fontType`, `FontType.EMBEDDED_CFF` | Both return `"embeddedCFF"`. The static constant is an own, non-enumerable property. In SWF 9 the member is absent and direct access raises ReferenceError 1069. |
| `Font.registerFont(font:Class):void` | Supply the linked class. Repeated registration of the same face adds no duplicate. |
| `Font.enumerateFonts(false):Array` | Enumerate the embedded faces and registered classes visible in this context. |
| `hasGlyphs(str:String):Boolean` | Test Unicode scalars against the face. Empty text passes. A missing glyph fails. This does not measure a shaped string. |

## Storage and execution

The [library builder](../src/swf/timeline_library.cpp) opens the tag through [fvm_swf_font4_open](FVM_SWF_FONT4_OPEN.md) and keeps a managed snapshot. A movie can hold at most 16 CFF faces and 64 MiB total tag bodies within this catalog. The [Font methods](../src/avm2/font.cpp) reopen a snapshot for a coverage check, charge execution work for copying and character lookup and release the native handle before returning. The managed face survives collection between frames. Multiple small calls reopen the face each time, so test a whole caption in one call.

Legacy TextField and static SWF text do not use these CFF records. Device fonts, nested definitions, cross-movie CFF import, full FTE TextBlock/TextLine and comparison against a historical player remain outside this check. Use the [native layout API](TEXT_LAYOUT.md) for outlines. See [limits](SWF_HOST_LIMITS.md) and the [SWF 10 format, DefineFont4](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=198).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_swf_font4_open` | function | [include/flashvm/swf_font4.h:34](../include/flashvm/swf_font4.h#L34) |
<!-- source-links:end -->
