# Selection.addListener

[Русский](../ru/Selection.addListener.md)

Subscribe an object to onSetFocus(oldFocus, newFocus). Registration persists until removal or context teardown.

## Syntax

```actionscript
addListener(listener:Object):Void
```

## Parameters

- `listener` — Listener object in the same context. Pass the same object to remove it.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.594 introduced this implementation. Uses FlashVM's context-local focus notifications in both players.

## Example

```actionscript
var entry = new Object();
entry.onSetFocus = function(oldFocus, newFocus) { trace(Selection.getFocus()); };
Selection.addListener(entry);
```

## See also

[Selection](Selection.md) · [Selection.removeListener](Selection.removeListener.md) · [FlashVM implementation guide](../../../flashVM/doc/INPUT_TEXT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#addListener%28%29)
