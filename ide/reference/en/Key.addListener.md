# Key.addListener

[Русский](../ru/Key.addListener.md)

Subscribe an object to onKeyDown and onKeyUp. Registration persists until removal or context teardown.

## Syntax

```actionscript
addListener(listener:Object):Void
```

## Parameters

- `listener` — Listener object in the same context. Pass the same object to remove it.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.590 introduced this implementation. The host must install Key and dispatch keyboard events. The paired player uses the same context-local subscription mechanism.

## Example

```actionscript
var entry = new Object();
entry.onKeyDown = function() { trace(Key.getCode()); };
Key.addListener(entry);
```

## See also

[Key](Key.md) · [Key.removeListener](Key.removeListener.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD_LISTENERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#addListener%28%29)
