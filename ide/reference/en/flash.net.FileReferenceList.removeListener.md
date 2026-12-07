# flash.net.FileReferenceList.removeListener

[Русский](../ru/flash.net.FileReferenceList.removeListener.md)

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
- FlashVM uses an in-context broadcaster. A host multi-file chooser supplies selection events.

## Example

```actionscript
var files = new flash.net.FileReferenceList();
var listener = new Object();
listener.onSelect = function(value) { trace(value); };
files.addListener(listener);
trace(files.removeListener(listener));
```

## See also

[flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [flash.net.FileReferenceList.addListener](flash.net.FileReferenceList.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html#removeListener%28%29)
