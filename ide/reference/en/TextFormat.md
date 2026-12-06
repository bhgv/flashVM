# TextFormat

[Русский](../ru/TextFormat.md)

A format object describes font, glyph decoration and paragraph layout. Create one to keep a visual style reusable across text fields. Apply it to existing text with [setTextFormat](TextField.setTextFormat.md). Use [setNewTextFormat](TextField.setNewTextFormat.md) to choose the style for future text.

![Reusable format and field styles](../images/text-format.svg)

## Syntax

```actionscript
new TextFormat([font], [size], [color], [bold], [italic], [underline],
               [url], [target], [align], [leftMargin], [rightMargin],
               [indent], [leading]);
```

## Constructor parameters

All thirteen arguments are optional. An omitted setting starts as `null`. FlashVM also initializes the separate `kerning` property to `false`. A `null` setting leaves the field's current setting intact when the format is applied.

- [font](TextFormat.font.md) — Name of a family registered or embedded in this context.
- [size](TextFormat.size.md) — Font size in pixels. FlashVM accepts sizes from 1 through 4096.
- [color](TextFormat.color.md) — RGB integer from `0x000000` through `0xFFFFFF`. It has no alpha byte.
- [bold](TextFormat.bold.md), [italic](TextFormat.italic.md), [underline](TextFormat.underline.md) — Boolean style selections. The bold and italic flags select a registered face. Underline draws a separate bar.
- [url](TextFormat.url.md), [target](TextFormat.target.md) — Link destination and target window in classic Flash. FlashVM can store both fields. Applying an active hyperlink through the current uniform field formatter reports unsupported.
- [align](TextFormat.align.md) — `"left"`, `"center"` or `"right"`. `"justify"` is a Flash Player 8 option and depends on the FlashVM text profile.
- [leftMargin](TextFormat.leftMargin.md), [rightMargin](TextFormat.rightMargin.md), [indent](TextFormat.indent.md) — Paragraph insets and first-line indentation in pixels.
- [leading](TextFormat.leading.md) — Extra distance in pixels between baselines. The final baseline step must stay positive.

## Result and errors

Returns a mutable format object. A text field copies the applied settings, so changing the format later requires another application. A missing face can fail when the format is measured or applied. [Measure the layout](TextFormat.getTextExtent.md) before choosing a field size.

## Availability

- Flash Player 6–8 in the AVM1 reference range. Flash Player 8 adds `kerning`, `letterSpacing` and justified alignment.
- FlashVM with the text library and a registered or embedded font. The current text implementation is available in the standalone player and the paired player. DisVM is optional. [FlashVM text contract](../../../flashVM/doc/STANDARD_TEXT.md)
- The AS3 `flash.text.TextFormat` has its own declaration and belongs to the IDE's AS3 editing profile.

## Example

In a SWF with a registered default font, create a field, apply a blue 18-pixel format to the greeting, and measure another string with the same format.

```actionscript
var label = this.createTextField("titleField", 1, 16, 20, 320, 55);
label.text = "Documentation";
var style = new TextFormat();
style.size = 18;
style.color = 0x174C69;
label.setTextFormat(style);
trace(style.getTextExtent(label.text).width);
```

The example displays the styled text. The trace gives its shaped advance in pixels.

[Working with text in Learning ActionScript 2.0 in Flash](https://open-flash.github.io/mirrors/learning-as2.pdf#page=393)
