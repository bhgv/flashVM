# SWF 10 · flash.text.engine.FontDescription

[Русский](AVM2_SWF10_FONT_DESCRIPTION.ru.md) · [Try it](../examples/actionscript/swf10_font_description/README.md) · [Option values](AVM2_SWF10_TEXT_OPTIONS.md) · [Embed a face](AVM2_SWF10_FONT4.md) · [FontMetrics](AVM2_SWF10_FONT_METRICS.md)

Use a description to keep a reusable font request. Check a particular face before choosing it for a caption. This fragment assumes the dictionary from [Font4Movie](../examples/actionscript/swf10_font4/Font4Movie.as).

```actionscript
import flash.text.engine.FontDescription;
import flash.text.engine.FontLookup;
import flash.text.engine.FontPosture;
import flash.text.engine.FontWeight;

var title:FontDescription = new FontDescription("FVM Shapes",
    FontWeight.BOLD, FontPosture.ITALIC, FontLookup.EMBEDDED_CFF);
var available:Boolean = FontDescription.isFontCompatible(
    title.fontName, title.fontWeight, title.fontPosture);
title.locked = true;
var subtitle:FontDescription = title.clone();
subtitle.fontWeight = FontWeight.NORMAL;
```

## Constructor and fields

Arguments are optional strings in the order shown. Use the same properties to make changes before locking.

| Property | Default | Allowed values |
|---|---|---|
| `fontName` | `"_serif"` | String |
| `fontWeight` | `"normal"` | FontWeight |
| `fontPosture` | `"normal"` | FontPosture |
| `fontLookup` | `"device"` | FontLookup |
| `renderingMode` | `"cff"` | RenderingMode |
| `cffHinting` | `"horizontalStem"` | CFFHinting |

- `locked:Boolean` starts false. After setting it to true, a write to any of these fields, including the lock, raises Error. Exact historical lock error numbers remain unverified.
- `clone():FontDescription` copies all six strings and returns an unlocked object. Changing the subtitle leaves the title bold.
- An unknown selector raises ArgumentError 2008. A null string raises TypeError 2007 in this implementation. A rejected write preserves the previous field.

## Check the family

`static isFontCompatible(fontName:String, fontWeight:String, fontPosture:String):Boolean` checks the current movie's CFF dictionary and registered faces. Only ASCII letters are case folded. Both style bits must match. A regular TextField outline cannot satisfy this request. Use `Font.hasGlyphs` separately to test individual characters. The lookup never scans installed fonts.

The [interpreter and JIT adapter](../src/avm2/font_description.cpp) passes a borrowed counted name and style bits to the [internal C ABI](../src/avm2/font_lookup.h). [Lookup](../src/avm2/font.cpp#L422) charges the caller per face and leaves the output untouched on failure. The [SWF 9 probe](../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as) expects the class to be absent.

getFontMetrics can now measure exact host-registered device slots. System font discovery, line composition and comparison with the historic player remain open. [Reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/FontDescription.html) · [Ledger](SWF_HOST_LIMITS.md).

Use [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.md) to combine this description with size, color, typography and text layout options.
