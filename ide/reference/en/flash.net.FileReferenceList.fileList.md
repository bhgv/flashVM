# flash.net.FileReferenceList.fileList

[Русский](../ru/flash.net.FileReferenceList.fileList.md)

Read the array published by the last successful multi-file selection. Each element holds its own selection token and metadata.

## Syntax

```actionscript
fileList:Array
```

## Result and behavior

The array starts empty. Cancellation or an invalid selection leaves the last published value in place.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReferenceList in SWF 8. Multi-selection needs a host chooser. FlashVM provides an optional GTK service in the standalone Linux player.

## Example

Run SWF 8 with a file chooser provider. Place a button named choose on the timeline and activate it by click or keyboard.

```actionscript
var files = new flash.net.FileReferenceList();
var listener = new Object();
listener.onSelect = function(list) { var selections = list.fileList; if (selections.length) { trace(selections[0].name); } };
files.addListener(listener);
choose.onRelease = function() { files.browse(); };
```

## See also

[flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [flash.net.FileReferenceList.browse](flash.net.FileReferenceList.browse.md) · [flash.net.FileReference.upload](flash.net.FileReference.upload.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html#fileList)
