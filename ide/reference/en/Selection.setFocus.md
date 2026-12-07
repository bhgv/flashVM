# Selection.setFocus

[Русский](../ru/Selection.setFocus.md)

Focus an eligible attached display object, or clear the current focus. Input TextFields can receive caret and range operations.

## Syntax

```actionscript
setFocus(newFocus:Object):Boolean
```

## Parameters

- `newFocus` — Eligible MovieClip, attached input TextField, resolvable path or null to clear. A MovieClip needs focusEnabled or a supported focus handler.

## Result and behavior

Returns whether the focus request was accepted. Accepted changes notify the old and new targets and then listeners.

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
trace(Selection.getFocus());
Selection.setFocus(null);
```

## See also

[Selection](Selection.md) · [Selection.getFocus](Selection.getFocus.md) · [Selection.setSelection](Selection.setSelection.md) · [FlashVM implementation guide](../../../flashVM/doc/INPUT_TEXT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#setFocus%28%29)
