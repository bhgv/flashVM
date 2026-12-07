# MovieClipLoader

[Русский](../ru/MovieClipLoader.md)

Request a SWF or supported image for an existing MovieClip or numbered level. Subscribe to load events for transfer status and first-frame initialization.

## Syntax

```actionscript
MovieClipLoader()
```

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports the loader in SWF 7–8 with a resource queuing provider installed. The host resolves URLs and supplies load events.

## Example

Put child.swf beside the current movie and run the player with a resource-load provider. The examples create a target clip named preview.

```actionscript
var target = _root.createEmptyMovieClip("preview", 1);
var loader = new MovieClipLoader();
var listener = new Object();
listener.onLoadInit = function(clip) { trace(clip._name); };
loader.addListener(listener);
loader.loadClip("child.swf", target);
```

## See also

[MovieClipLoader.loadClip](MovieClipLoader.loadClip.md) · [MovieClipLoader.getProgress](MovieClipLoader.getProgress.md) · [MovieClipLoader.unloadClip](MovieClipLoader.unloadClip.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MOVIE_LOADER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html)
