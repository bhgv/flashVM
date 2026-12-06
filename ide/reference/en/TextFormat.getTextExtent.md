# TextFormat.getTextExtent

[Русский](../ru/TextFormat.getTextExtent.md)

Measure a candidate string with a [TextFormat](TextFormat.md) before allocating a field.

## Syntax

```actionscript
format.getTextExtent(text:String, [width:Number]):Object
```

## Parameters

- `text` — Text to shape with the format and the registered or embedded font in the context.
- `width` — Optional positive width in pixels for wrapping. Omit it to use natural line widths.

## Result and errors

Returns `ascent`, `descent`, `width`, `height`, `textFieldWidth` and `textFieldHeight`, all in pixels. The two field dimensions include a total 4-pixel gutter. In FlashVM, field width also includes the configured left and right margins and block indent. Unsupported formatting, a missing font or nonpositive width can fail.

## Availability

Flash Player 6–8 in the AVM1 reference range. FlashVM needs its text library and a loaded font. DisVM is optional.

## Example

With a default font registered, compare the natural and wrapped heights of the same string.

```actionscript
var format = new TextFormat();
format.size = 18;
var sample = "See the full API reference";
trace(format.getTextExtent(sample).height);
trace(format.getTextExtent(sample, 80).height);
```

[Provider guide](../../../flashVM/doc/STANDARD_TEXT.md)
