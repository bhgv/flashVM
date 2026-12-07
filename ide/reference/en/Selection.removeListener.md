# Selection.removeListener

[Русский](../ru/Selection.removeListener.md)

Unsubscribe a previously registered object. Pass its exact identity.

## Syntax

```actionscript
removeListener(listener:Object):Boolean
```

## Parameters

- `listener` — Listener object in the same context. Pass the same object to remove it.

## Result and behavior

Returns whether that object was removed. Later deliveries omit it.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.594 introduced this implementation. Uses FlashVM's context-local focus notifications in both players.

## Example

```actionscript
var entry = new Object();
entry.onSetFocus = function(oldFocus, newFocus) { trace(Selection.getFocus()); };
Selection.addListener(entry);
trace(Selection.removeListener(entry));
```

## See also

[Selection](Selection.md) · [Selection.addListener](Selection.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/INPUT_TEXT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#removeListener%28%29)
