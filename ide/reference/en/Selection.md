# Selection

[Русский](../ru/Selection.md)

Inspect and change focus or the selection inside the focused TextField. The same context tracks both script and host focus.

## Syntax

```actionscript
Selection
```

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
Selection.setSelection(0, 5);
trace(Selection.getEndIndex()); // 5
```

## See also

[Selection.getFocus](Selection.getFocus.md) · [Selection.setFocus](Selection.setFocus.md) · [Selection.setSelection](Selection.setSelection.md) · [FlashVM implementation guide](../../../flashVM/doc/INPUT_TEXT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html)
