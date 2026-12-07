# Selection.setSelection

[Русский](../ru/Selection.setSelection.md)

Select a range in the focused TextField or collapse the range to a caret by supplying equal offsets.

## Syntax

```actionscript
setSelection(beginIndex:Number, endIndex:Number):Void
```

## Parameters

- `beginIndex` — Start offset in UTF-16 units from 0.
- `endIndex` — End offset in UTF-16 units. The character at the end offset lies beyond the range.

## Result and behavior

The runtime clamps offsets to the field and respects Unicode scalar boundaries. The selection applies to the focused field.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- The SDL host supplies FlashVM Selection in SWF 6–8. Both players keep focus and selection in their own context.

## Example

Use an attached input TextField. The sample creates one on the root clip.

```actionscript
_root.createTextField("sample", 1, 0, 0, 180, 22);
var field = _root.sample;
field.type = "input";
field.text = "FlashVM";
Selection.setFocus(field);
Selection.setSelection(1, 4);
trace(Selection.getBeginIndex()); // 1
```

## See also

[Selection](Selection.md) · [Selection.getBeginIndex](Selection.getBeginIndex.md) · [Selection.getEndIndex](Selection.getEndIndex.md) · [Selection.getCaretIndex](Selection.getCaretIndex.md) · [FlashVM implementation guide](../../../flashVM/doc/INPUT_TEXT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#setSelection%28%29)
