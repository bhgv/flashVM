# TextFormat.tabStops

[Русский](../ru/TextFormat.tabStops.md) · [TextFormat](TextFormat.md)

Array of tab positions in pixels from the line origin. Specify positions in increasing order and put tab characters in the text at the columns to align.

## Property

```actionscript
format.tabStops:Array
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.tabStops = [40, 100];
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_TABS.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#tabStops)
