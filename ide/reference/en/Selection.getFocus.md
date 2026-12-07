# Selection.getFocus

[Русский](../ru/Selection.getFocus.md)

Return the native target path of the focused display object, for example _level0.sample.

## Syntax

```actionscript
getFocus():String
```

## Result and behavior

Returns null when nothing is focused or the target has detached. This does not transfer the object itself.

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
```

## See also

[Selection](Selection.md) · [Selection.setFocus](Selection.setFocus.md) · [FlashVM implementation guide](../../../flashVM/doc/INPUT_TEXT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#getFocus%28%29)
