# flash.net.FileReference.modificationDate

[Русский](../ru/flash.net.FileReference.modificationDate.md)

Read the last modification time as a Date when supplied by the chooser provider.

## Syntax

```actionscript
modificationDate:Date
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReference in SWF 8 with an authorized chooser or transfer service supplied by the host. The standalone Linux GTK chooser is optional.

## Example

Run SWF 8 with a file chooser provider. Place a button named choose on the timeline and activate it by click or keyboard.

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(selected) { if (selected.modificationDate) { trace(selected.modificationDate.getTime()); } };
file.addListener(listener);
choose.onRelease = function() { file.browse(); };
```

## See also

[flash.net.FileReference](flash.net.FileReference.md) · [Date.getTime](Date.getTime.md) · [flash.net.FileReference.creationDate](flash.net.FileReference.creationDate.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#modificationDate)
