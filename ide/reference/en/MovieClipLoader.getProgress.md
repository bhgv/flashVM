# MovieClipLoader.getProgress

[Русский](../ru/MovieClipLoader.getProgress.md)

Read a fresh object with bytesLoaded and bytesTotal for a target. A total of zero can mean the provider does not yet know the size.

## Syntax

```actionscript
getProgress(target:Object):Object
```

## Parameters

- `target` — MovieClip instance, target path or nonnegative stage level number.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports the loader in SWF 7–8 with a resource queuing provider installed. The host resolves URLs and supplies load events.

## Example

Put child.swf beside the current movie and run the player with a resource-load provider. The examples create a target clip named preview.

```actionscript
var target = _root.createEmptyMovieClip("preview", 1);
var loader = new MovieClipLoader();
loader.loadClip("child.swf", target);
var stats = loader.getProgress(target);
trace(stats.bytesLoaded);
```

## See also

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.loadClip](MovieClipLoader.loadClip.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MOVIE_LOADER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#getProgress%28%29)
