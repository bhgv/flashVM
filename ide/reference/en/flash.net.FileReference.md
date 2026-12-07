# flash.net.FileReference

[Русский](../ru/flash.net.FileReference.md)

Ask the host to choose one file or destination. FlashVM retains an opaque selection and exposes metadata such as basename, size and type.

## Syntax

```actionscript
FileReference()
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReference in SWF 8 with an authorized chooser or transfer service supplied by the host. The standalone Linux GTK chooser is optional.

## Example

Run SWF 8 with a file chooser provider. Place a button named choose on the timeline and activate it by click or keyboard.

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(selected) { trace(selected.name); };
file.addListener(listener);
choose.onRelease = function() { file.browse(); };
```

## See also

[flash.net.FileReference.browse](flash.net.FileReference.browse.md) · [flash.net.FileReference.upload](flash.net.FileReference.upload.md) · [flash.net.FileReference.download](flash.net.FileReference.download.md) · [flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html)
