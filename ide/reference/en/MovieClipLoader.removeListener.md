# MovieClipLoader.removeListener

[Русский](../ru/MovieClipLoader.removeListener.md)

Remove an object from this instance's notification list.

## Syntax

```actionscript
removeListener(listener:Object):Boolean
```

## Parameters

- `listener` — The same object passed to addListener.

## Result and behavior

Returns true if a matching registration was removed.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM broadcasts queued load events in SWF 7–8 with a load provider installed.

## Example

```actionscript
var loader = new MovieClipLoader();
var listener = new Object();
listener.onLoadInit = function(value) { trace(value); };
loader.addListener(listener);
trace(loader.removeListener(listener));
```

## See also

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.addListener](MovieClipLoader.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MOVIE_LOADER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#removeListener%28%29)
