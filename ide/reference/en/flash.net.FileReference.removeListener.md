# flash.net.FileReference.removeListener

[Русский](../ru/flash.net.FileReference.removeListener.md)

Remove an object from this instance's notification list.

## Syntax

```actionscript
removeListener(listener:Object):Boolean
```

## Parameters

- `listener` — The same object passed to addListener.

## Result and behavior

Returns true if a matching registration was removed.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM uses an in-context broadcaster. The chooser or transfer host provides events.

## Example

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(value) { trace(value); };
file.addListener(listener);
trace(file.removeListener(listener));
```

## See also

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.addListener](flash.net.FileReference.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#removeListener%28%29)
