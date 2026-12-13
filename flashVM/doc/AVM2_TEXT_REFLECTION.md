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
| Appearance and layout | `textColor`, background and border flags/colors, `wordWrap`, `multiline`, `autoSize`, `textWidth`, `textHeight` and scroll positions map to native fields. HTML and font selection have the limits of the native text engine. |
| Formatting | `new TextFormat(...)`, `defaultTextFormat`, `getTextFormat(beginIndex, endIndex)` and `setTextFormat(format, beginIndex, endIndex)` use managed style objects. With both indices omitted, the range covers the text. |
| Input | `TextFieldType.INPUT`, `displayAsPassword`, `maxChars`, `restrict` and `selectable` use the existing TextField controls. Full selection and caret APIs, styling classes, advanced text events and AS3 font registration remain open. |

`TextFormatAlign` supplies `LEFT`, `CENTER`, `RIGHT` and `JUSTIFY` for
`TextFormat.align`. `FontStyle` supplies `REGULAR`, `BOLD`, `ITALIC` and
`BOLD_ITALIC`, and `FontType` supplies `DEVICE` and `EMBEDDED`. These string
constants are read-only and can be read through a computed public property
name. `getDefinitionByName` returns the same built-in class object used by
a static import. [Text option bindings](../src/avm2/text_field.cpp) ·
[Source-built text test](../tests/fixtures/avm2/demo/TextMovie.as)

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
