# TextField.replaceText

[Русский](../ru/TextField.replaceText.md)

Replace a specified half-open interval of the plain text. The new string can insert, delete or overwrite characters.

## Syntax

```actionscript
field.replaceText(beginIndex:Number, endIndex:Number, newText:String):Void
```

## Parameters

- `beginIndex` — Zero-based UTF-16 boundary before the first unit in the range. Use a boundary between complete Unicode scalars.
- `endIndex` — Exclusive UTF-16 end, at most `length`. A boundary splitting a surrogate pair is unsupported.
- `newText` — Replacement Unicode string. Use an empty string to delete, or equal indices to insert at one boundary.

## Result and errors

Returns no value and recalculates geometry as needed. Invalid ranges, a cut through a surrogate pair or exceeding the field's text limit fail. A programmatic change may update scroll observers without user `onChanged`.

## Availability

Classic Flash Player 7+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Replace the first three units while keeping the rest of the label. Output shows `Blue pen`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Red pen";
field.replaceText(0, 3, "Blue");
trace(field.text);
```

[TextField](TextField.md) · [TextField.length](TextField.length.md) · [TextField.replaceSel](TextField.replaceSel.md) · [TextField.text](TextField.text.md) · [TextField.onScroller](TextField.onScroller.md) · [Provider guide](../../../flashVM/doc/TEXT_EDIT_EVENTS.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1556) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#replaceText%28%29)
