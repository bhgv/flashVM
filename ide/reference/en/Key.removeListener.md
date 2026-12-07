# Key.removeListener

[Русский](../ru/Key.removeListener.md)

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
- FlashVM 0.590 introduced this implementation. The host must install Key and dispatch keyboard events. The paired player uses the same context-local subscription mechanism.

## Example

```actionscript
var entry = new Object();
entry.onKeyDown = function() { trace(Key.getCode()); };
Key.addListener(entry);
trace(Key.removeListener(entry));
```

## See also

[Key](Key.md) · [Key.addListener](Key.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD_LISTENERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#removeListener%28%29)
