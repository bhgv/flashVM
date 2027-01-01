# MovieClip.attachMovie

[Русский](../ru/MovieClip.attachMovie.md)

Instantiate an exported MovieClip symbol from the receiver's SWF library. Several instances can use one definition while keeping separate timelines.

## Syntax

```actionscript
parent.attachMovie(id:String, name:String, depth:Number, [initObject:Object]):MovieClip
```

## Parameters

- `id` — The export or linkage identifier as stored in the movie library.
- `name` — Instance name on the parent. Use a unique string without a NUL character.
- `depth` — Integer child depth in this parent, from −16384 through 1048575 in FlashVM. Use nonnegative depths for dynamically managed artwork.
- `initObject` — Optional object whose enumerable properties are applied to the new clip before its registered constructor. Primitive values are ignored.

## Result and errors

Returns the new instance after publication and class initialization when available. Without a matching exported clip symbol the result is undefined. A successful call replaces any display object on that depth. An exception in a registered constructor propagates after publication.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

In the Graphic Editor, create or import a MovieClip symbol, export it under linkage `Badge`, and add this frame script to the containing movie. Play the exported SWF. Output shows `preview` after successful attachment.

```actionscript
var badge = _root.attachMovie("Badge", "preview", 12);
if (badge) {
    trace(badge._name);
}
```

[MovieClip](MovieClip.md) · [MovieClip.duplicateMovieClip](MovieClip.duplicateMovieClip.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [Authoring a symbol](../../MOVIECLIP-AUTHORING.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Implementation](../../../flashVM/src/standard/movieclip_attachment.inc#L158) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#attachMovie%28%29)
