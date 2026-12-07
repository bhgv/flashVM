# flash.net.FileReferenceList

[Русский](../ru/flash.net.FileReferenceList.md)

Ask the host to select multiple files. Each selected entry is a separate FileReference; an empty selection leaves the prior list intact.

## Syntax

```actionscript
FileReferenceList()
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReferenceList in SWF 8. Multi-selection needs a host chooser. FlashVM provides an optional GTK service in the standalone Linux player.

## Example

Run SWF 8 with a file chooser provider. Place a button named choose on the timeline and activate it by click or keyboard.

```actionscript
var files = new flash.net.FileReferenceList();
var listener = new Object();
listener.onSelect = function(list) { trace(list.fileList.length); };
files.addListener(listener);
choose.onRelease = function() { files.browse(); };
```

## See also

[flash.net.FileReferenceList.browse](flash.net.FileReferenceList.browse.md) · [flash.net.FileReferenceList.fileList](flash.net.FileReferenceList.fileList.md) · [flash.net.FileReference](flash.net.FileReference.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html)
