# Selection.getCaretIndex

[Русский](../ru/Selection.getCaretIndex.md)

Read the caret position or active selection end as a zero-based UTF-16 offset in the focused field.

## Syntax

```actionscript
getCaretIndex():Number
```

## Result and behavior

Returns −1 whenever an input field lacks focus.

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
trace(Selection.getCaretIndex()); // 4
```

## See also

[Selection](Selection.md) · [Selection.setSelection](Selection.setSelection.md) · [FlashVM implementation guide](../../../flashVM/doc/INPUT_TEXT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#getCaretIndex%28%29)
