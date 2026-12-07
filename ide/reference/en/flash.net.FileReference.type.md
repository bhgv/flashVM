# flash.net.FileReference.type

[Русский](../ru/flash.net.FileReference.type.md)

Read the host's type label, typically an extension or another platform type descriptor.

## Syntax

```actionscript
type:String
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReference in SWF 8 with an authorized chooser or transfer service supplied by the host. The standalone Linux GTK chooser is optional.

## Example

Run SWF 8 with a file chooser provider. Place a button named choose on the timeline and activate it by click or keyboard.

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(selected) { trace(selected.type); };
file.addListener(listener);
choose.onRelease = function() { file.browse(); };
```

## See also

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.name](flash.net.FileReference.name.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#type)
