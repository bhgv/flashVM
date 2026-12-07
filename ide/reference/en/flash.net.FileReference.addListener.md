# flash.net.FileReference.addListener

[Русский](../ru/flash.net.FileReference.addListener.md)

Register an object to receive events from this instance. Set the desired callback properties on the listener before starting the operation.

## Syntax

```actionscript
addListener(listener:Object):Boolean
```

## Parameters

- `listener` — Object containing handlers for this instance's events.

## Result and behavior

Returns whether registration was accepted. Retain the same listener identity for removal.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM uses an in-context broadcaster. The chooser or transfer host provides events.

## Example

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(value) { trace(value); };
trace(file.addListener(listener));
```

## See also

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.removeListener](flash.net.FileReference.removeListener.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#addListener%28%29)
