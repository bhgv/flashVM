# flash.net.FileReference.browse

[Русский](../ru/flash.net.FileReference.browse.md)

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
- FlashVM exposes FileReference in SWF 8 with an authorized chooser or transfer service supplied by the host. The standalone Linux GTK chooser is optional.

## Example

Run SWF 8 with a file chooser provider. Place a button named choose on the timeline and activate it by click or keyboard.

```actionscript
var file = new flash.net.FileReference();
var pictures = new Object();
pictures.description = "Images";
pictures.extension = "*.png;*.jpg";
choose.onRelease = function() { trace(file.browse([pictures])); };
```

## See also

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.name](flash.net.FileReference.name.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#browse%28%29)
