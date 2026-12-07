# flash.net.FileReference.cancel

[Русский](../ru/flash.net.FileReference.cancel.md)

Cancel this object's pending operation and fence its late completion events.

## Syntax

```actionscript
cancel():Void
```

## Result and behavior

Calling after completion leaves the last selection untouched. In-progress desktop downloads discard unpublished data.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes FileReference in SWF 8 with an authorized chooser or transfer service supplied by the host. The standalone Linux GTK chooser is optional.

## Example

Place buttons named choose and stopButton on the timeline. Run with a provider that supports cancellation.

```actionscript
var file = new flash.net.FileReference();
choose.onRelease = function() { file.browse(); };
stopButton.onRelease = function() { file.cancel(); };
```

## See also

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.browse](flash.net.FileReference.browse.md) · [flash.net.FileReference.download](flash.net.FileReference.download.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#cancel%28%29)
