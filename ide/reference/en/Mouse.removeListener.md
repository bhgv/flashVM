# Mouse.removeListener

[Русский](../ru/Mouse.removeListener.md)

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
- FlashVM 0.595 introduced this implementation. FlashVM receives primary pointer events from the host, including a primary touch contact.

## Example

```actionscript
var entry = new Object();
entry.onMouseDown = function() { trace(_root._xmouse); };
Mouse.addListener(entry);
trace(Mouse.removeListener(entry));
```

## See also

[Mouse](Mouse.md) · [Mouse.addListener](Mouse.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/MOUSE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html#removeListener%28%29)
