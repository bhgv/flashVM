# SWF 10 · flash.text.engine.ElementFormat

[Русский](AVM2_SWF10_ELEMENT_FORMAT.ru.md) · [Run the example](../examples/actionscript/swf10_element_format/README.md) · [FontDescription](AVM2_SWF10_FONT_DESCRIPTION.md) · [Option values](AVM2_SWF10_TEXT_OPTIONS.md) · [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.md) · [FontMetrics](AVM2_SWF10_FONT_METRICS.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md)

A format combines a font request and text style properties in a managed AS3 object. It can be prepared independently of text layout.

```actionscript
import flash.text.engine.ElementFormat;
import flash.text.engine.FontDescription;
import flash.text.engine.Kerning;

var body:ElementFormat = new ElementFormat(new FontDescription("_serif"), 14, 0x223344);
body.kerning = Kerning.ON;
body.locked = true;
var heading:ElementFormat = body.clone();
heading.fontSize = 24;
```

## Constructor and properties

The optional constructor arguments are in the order shown. Every field is readable and writable before locking.

| Property | Type | Default / values |
|---|---|---|
| fontDescription | FontDescription | New independent default FontDescription |
| fontSize | Number | 12, nonnegative |
| color | uint | 0 |
| alpha | Number | 1, clamped to 0–1 |
| textRotation | String | auto (TextRotation) |
| dominantBaseline | String | roman (TextBaseline except useDominantBaseline) |
| alignmentBaseline | String | useDominantBaseline (TextBaseline) |
| baselineShift | Number | 0 |
| kerning | String | on (Kerning) |
| trackingRight | Number | 0 |
| trackingLeft | Number | 0 |
| locale | String | en |
| breakOpportunity | String | auto (BreakOpportunity) |
| digitCase | String | default (DigitCase) |
| digitWidth | String | default (DigitWidth) |
| ligatureLevel | String | common (LigatureLevel) |
| typographicCase | String | default (TypographicCase) |

Passing null or omitting the first constructor argument creates a new default description. The format locks its FontDescription upon successful construction or replacement. Replacing a description on an unlocked format leaves the old description locked. A rejected operation leaves all previous fields and input locks unchanged. The clone has its own locked copy of the font description.

`locked:Boolean` starts false. When set to true, a subsequent property write, including a write to locked itself, fails with Error. `clone():ElementFormat` returns an independent unlocked style with the same fields. Type coercion uses the native class identity, not an arbitrary Object with matching field names.

A negative font size raises ArgumentError 2004. Unknown option strings raise ArgumentError 2008. Null string fields or a null fontDescription setter raise TypeError 2007; incompatible fontDescription values raise TypeError 1034. Exact historical error identifiers, order of validation, nonfinite numeric fields and clone identity have not been compared against an Adobe reference player.

## Implementation and limits

The [native managed record](../src/avm2/element_format.cpp) holds all referenced values and class identities in GC-visible slots; interpreter and native JIT share the property and constructor helpers. [SWF 9 gating probe](../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as) expects ElementFormat to be absent. [GC fixture](../tests/fixtures/avm2/swf10_element_format_gc/ElementFormatGCMovie.as) keeps styles across a collection and tests clone behavior. This record now supports [getFontMetrics](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.md) and ContentElement leaves. Visual TextBlock composition, shaping and text line geometry remain future FTE work. Nonfinite field values must be validated before actual layout, which is not yet implemented.
