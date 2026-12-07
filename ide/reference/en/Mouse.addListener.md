# Mouse.addListener

[Русский](../ru/Mouse.addListener.md)

Subscribe an object to onMouseDown, onMouseMove and onMouseUp. Registration persists until removal or context teardown.

## Syntax

```actionscript
addListener(listener:Object):Void
```

## Parameters

- `listener` — Listener object in the same context. Pass the same object to remove it.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.595 introduced this implementation. FlashVM receives primary pointer events from the host, including a primary touch contact.

## Example

```actionscript
var entry = new Object();
entry.onMouseDown = function() { trace(_root._xmouse); };
Mouse.addListener(entry);
```

## See also

[Mouse](Mouse.md) · [Mouse.removeListener](Mouse.removeListener.md) · [FlashVM implementation guide](../../../flashVM/doc/MOUSE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html#addListener%28%29)
