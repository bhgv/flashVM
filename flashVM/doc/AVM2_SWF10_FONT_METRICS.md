# SWF 10 · FontMetrics

[Русский](AVM2_SWF10_FONT_METRICS.ru.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.md) · [getFontMetrics](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.md) · [Runnable tutorials](../examples/actionscript/swf10_font_metrics/README.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md)

A FontMetrics is a mutable snapshot of font design measurements at an ElementFormat's requested size. Unlike a text layout, it has no string, glyph placements or display node. It can describe an em square and the horizontal decorations and script positioning needed by a future line compositor. The original nine SWF 10 fields are admitted; the later `lineGap` property/constructor argument is not exposed yet.

## Construct your own snapshot

```actionscript
import flash.geom.Rectangle;
import flash.text.engine.FontMetrics;

var m:FontMetrics = new FontMetrics(new Rectangle(0, -16, 20, 20),
    -5, 1, 2, 1, 3, 0.5, -8, 0.6);
trace(m.emBox.height);
m.underlineThickness = 2;
```

All nine constructor parameters are required in the shown order. They are also public mutable fields; the supplied Rectangle is retained, not cloned (null is accepted). Number fields accept normal AS3 numeric values. Incompatible Rectangle assignment raises TypeError 1034; unknown members raise ReferenceError 1056; the class is sealed. A snapshot from the measurement method has a newly allocated Rectangle, independent even of another snapshot describing the same style.

## Fields and units

| Property | Type | Meaning and measurement source |
| --- | --- | --- |
| emBox | Rectangle | x=0, y from the negative scaled face ascender; width and height equal the requested em size. This is FlashVM's em-square convention, not a glyph ink bounding box. |
| strikethroughOffset | Number | OS/2 yStrikeoutPosition, negated for y-down coordinate space. |
| strikethroughThickness | Number | Full bar thickness from OS/2 yStrikeoutSize. |
| underlineOffset | Number | Negated design underline center as normalized by FreeType. |
| underlineThickness | Number | Full design underline thickness as normalized by FreeType. |
| subscriptOffset | Number | OS/2 ySubscriptYOffset, positive downward. |
| subscriptScale | Number | OS/2 ySubscriptYSize divided by unitsPerEm. |
| superscriptOffset | Number | Negated OS/2 ySuperscriptYOffset. |
| superscriptScale | Number | OS/2 ySuperscriptYSize divided by unitsPerEm. |

All measurements except the scales are in pixels, relative to the baseline. Optional unavailable metrics are NaN (including nonpositive authored thickness or scale), not fabricated offsets. A size of zero gives zero lengths for available measurements, but the scale ratios remain unchanged. The constructor itself does not impose these design-data semantics on explicitly supplied numbers.

## Shared native architecture

The internal C90 interface [font_fte_metrics.h](../src/capi/font_fte_metrics.h) declares [`FVM_FTEFontMetrics`](../src/capi/font_fte_metrics.h#L19) and [`fvm_font_fte_metrics`](../src/capi/font_fte_metrics.cpp#L15). It copies scaled face measurements, does not allocate managed values, and does not render glyphs. Inputs: existing borrowed owner-thread font handle, requested pixels in [0,4096], writable output. Invalid arguments return INVALID_ARGUMENT; absent scalable face or NO_FONTS returns UNSUPPORTED. Output is unchanged on failure. Optional scalar data can be NaN; internal line_gap is populated from OS/2 sTypoLineGap (otherwise face height minus ascender plus descender) for future composition. No new public ABI. [Implementation](../src/capi/font_fte_metrics.cpp).

The [owner/movie lookup](../src/avm2/font_lookup.h) [`fvm_avm2_font_metrics`](../src/avm2/font_lookup.cpp#L241) accepts a counted family, exact style flags, embedded selector 0 or 1, size and output. It reuses the CFF catalog search behind isFontCompatible or the context's registered device slots, charges the work budget and opens/destroys a detached native font. NOT_FOUND indicates absence; NO_FONTS returns UNSUPPORTED; allocation and work failures propagate. Serialize all access on the VM owner thread and keep the movie and requested values rooted. Unlike device-name discovery, no system service is invoked. AS3 property dispatch and actual JIT reach the same [managed value implementation](../src/avm2/font_metrics_value.cpp).

## Limits

Only exact registered device/style slots and real embedded CFF; no OS font discovery or fallback, no CJK baseline tables, no layout or shaping from this class. Historic Adobe Player behavior for missing font or optional metrics and emBox placement is not yet verified. See the [Adobe/AIR reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/FontMetrics.html) for the historical API and the [host ledger](SWF_HOST_LIMITS.md) for acceptance boundaries.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_font_metrics` | function | [src/avm2/font_lookup.cpp:241](../src/avm2/font_lookup.cpp#L241) |
| `fvm_font_fte_metrics` | function | [src/capi/font_fte_metrics.cpp:15](../src/capi/font_fte_metrics.cpp#L15) |
| `FVM_FTEFontMetrics` | struct | [src/capi/font_fte_metrics.h:19](../src/capi/font_fte_metrics.h#L19) |
<!-- source-links:end -->
