# MovieClipLoader.unloadClip

[Русский](../ru/MovieClipLoader.unloadClip.md)

Cancel a pending load and clear the specified target. On a numbered target the operation removes that level.

## Syntax

```actionscript
unloadClip(target:Object):Boolean
```

## Parameters

- `target` — MovieClip instance, target path or nonnegative stage level number.

## Result and behavior

Returns whether the unload request was accepted. Removing a numbered level leaves other levels intact.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports the loader in SWF 7–8 with a resource queuing provider installed. The host resolves URLs and supplies load events.

## Example

Put child.swf beside the current movie and run the player with a resource-load provider. The examples create a target clip named preview.

```actionscript
var target = _root.createEmptyMovieClip("preview", 1);
var loader = new MovieClipLoader();
loader.loadClip("child.swf", target);
trace(loader.unloadClip(target));
```

## See also

[MovieClipLoader](MovieClipLoader.md) · [MovieClipLoader.loadClip](MovieClipLoader.loadClip.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MOVIE_LOADER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html#unloadClip%28%29)
