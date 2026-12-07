# flash.net.FileReferenceList.addListener

[Русский](../ru/flash.net.FileReferenceList.addListener.md)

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
- FlashVM uses an in-context broadcaster. A host multi-file chooser supplies selection events.

## Example

```actionscript
var files = new flash.net.FileReferenceList();
var listener = new Object();
listener.onSelect = function(value) { trace(value); };
trace(files.addListener(listener));
```

## See also

[flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [flash.net.FileReferenceList.removeListener](flash.net.FileReferenceList.removeListener.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html#addListener%28%29)
