# flash.net.FileReferenceList.browse

[Русский](../ru/flash.net.FileReferenceList.browse.md)

Ask the host to open a native file chooser. Initiate the call directly from a permitted user gesture.

## Syntax

```actionscript
browse([typelist:Array]):Boolean
```

## Parameters

- `typelist` — Optional array of filter records. The native GTK provider accepts description plus semicolon-separated extension patterns.

## Result and behavior

True means that the host queued the chooser. A selection arrives through onSelect and dismissal through onCancel.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReferenceList in SWF 8. Multi-selection needs a host chooser. FlashVM provides an optional GTK service in the standalone Linux player.

## Example

Run SWF 8 with a file chooser provider. Place a button named choose on the timeline and activate it by click or keyboard.

```actionscript
var files = new flash.net.FileReferenceList();
var pictures = new Object();
pictures.description = "Images";
pictures.extension = "*.png;*.jpg";
choose.onRelease = function() { trace(files.browse([pictures])); };
```

## See also

[flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [flash.net.FileReferenceList.fileList](flash.net.FileReferenceList.fileList.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html#browse%28%29)
