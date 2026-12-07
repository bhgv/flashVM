# MovieClipLoader.addListener

[Русский](../ru/MovieClipLoader.addListener.md)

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

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM broadcasts queued load events in SWF 7–8 with a load provider installed.

## Example

```actionscript
var loader = new MovieClipLoader();
var listener = new Object();
listener.onLoadInit = function(value) { trace(value); };
trace(loader.addListener(listener));
```

## See also

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.removeListener](MovieClipLoader.removeListener.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MOVIE_LOADER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#addListener%28%29)
