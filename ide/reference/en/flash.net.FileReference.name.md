# flash.net.FileReference.name

[Русский](../ru/flash.net.FileReference.name.md)

Read the display basename of the selected file. The native path stays with the host.

## Syntax

```actionscript
name:String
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

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.browse](flash.net.FileReference.browse.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#name)
