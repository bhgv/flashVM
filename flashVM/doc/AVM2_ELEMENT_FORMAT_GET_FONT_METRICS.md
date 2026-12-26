# ElementFormat.getFontMetrics()

[Русский](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.ru.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.md) · [FontMetrics fields and C API](AVM2_SWF10_FONT_METRICS.md) · [Tutorial](../examples/actionscript/swf10_font_metrics/README.md)

## Syntax

```actionscript
public function getFontMetrics():FontMetrics
```

No parameters. Available from SWF 10. The receiver can be locked or unlocked. It is not modified: the method reads fontDescription (name, weight, posture, fontLookup) and fontSize. An embeddedCFF request matches the active movie's dictionary, then the explicit font registry, using the existing case-insensitive CFF comparator; a device request uses the exact counted name and style registered by the owner via [fvm_standard_text_register_font_variant](../include/flashvm/standard_text.h#L41). There is no implicit generic family fallback.

## Result and errors

A newly allocated FontMetrics and emBox Rectangle, detached from subsequent style/font changes. Numeric outputs follow the [field contract](AVM2_SWF10_FONT_METRICS.md); unknown optional values are NaN. Size zero is valid, maximum 4096 pixels in this profile. Invalid/NaN/out-of-range size raises ArgumentError 2004. Extra arguments raise ArgumentError 1063. A missing face or disabled fonts raises Error (errorID 0); native allocation, cancellation and work-budget failures propagate. Historic error behavior is not yet certified. Do not retain native font handles: this call closes its temporary font before returning. It runs synchronously on the VM owner thread with no new OS access or asynchronous operation.

## Example

```actionscript
import flash.text.engine.ElementFormat;
import flash.text.engine.FontDescription;
import flash.text.engine.FontMetrics;
var f:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "bold"), 20);
var m:FontMetrics = f.getFontMetrics();
trace(m.emBox.width);
```

Register that family and bold slot in the C host before executing the movie. See the [complete host test](../tests/avm2_font_metrics_device.cpp) and [tutorial](../examples/actionscript/swf10_font_metrics/README.md). No system font is needed for the linked CFF scenario.

[Native implementation](../src/avm2/font_metrics_value.cpp) · [Historical API](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/ElementFormat.html#getFontMetrics())

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_standard_text_register_font_variant` | function | [include/flashvm/standard_text.h:41](../include/flashvm/standard_text.h#L41) |
<!-- source-links:end -->
