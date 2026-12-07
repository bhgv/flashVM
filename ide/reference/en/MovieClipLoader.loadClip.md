# MovieClipLoader.loadClip

[Русский](../ru/MovieClipLoader.loadClip.md)

Queue a load into the chosen target. The target MovieClip can retain its identity when content is replaced.

## Syntax

```actionscript
loadClip(url:String, target:Object):Boolean
```

## Parameters

- `url` — Resource path or URL. Relative paths resolve from the source movie.
- `target` — MovieClip instance, target path or nonnegative stage level number.

## Result and behavior

True indicates queue acceptance. Listen for onLoadInit before using new timeline objects and onLoadError to handle failure.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports the loader in SWF 7–8 with a resource queuing provider installed. The host resolves URLs and supplies load events.

## Example

Put child.swf beside the current movie and run the player with a resource-load provider. The examples create a target clip named preview.

```actionscript
var target = _root.createEmptyMovieClip("preview", 1);
var loader = new MovieClipLoader();
trace(loader.loadClip("child.swf", target));
```

## See also

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.getProgress](MovieClipLoader.getProgress.md) · [MovieClipLoader.unloadClip](MovieClipLoader.unloadClip.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MOVIE_LOADER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#loadClip%28%29)
