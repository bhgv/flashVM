# MovieClip.createEmptyMovieClip

[Русский](../ru/MovieClip.createEmptyMovieClip.md)

Create an empty, one-frame child inside an existing clip. Draw into it, add its own children or use it as a container for imported graphics.

## Syntax

```actionscript
parent.createEmptyMovieClip(name:String, depth:Number):MovieClip
```

## Parameters

- `name` — Instance name on the parent. Use a unique string without a NUL character.
- `depth` — Integer child depth in this parent, from −16384 through 1048575 in FlashVM. Use nonnegative depths for dynamically managed artwork.

## Result and errors

Returns the new clip and installs it at the given depth. An occupied slot is replaced. A child of imported content retains access to the symbol library. Invalid name or depth fails before publication.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Draw a filled caption background three sides at a time; the fill closes the last side. The trace shows `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
trace(clip._width);
```

[MovieClip](MovieClip.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [MovieClip.getNextHighestDepth](MovieClip.getNextHighestDepth.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.attachMovie](MovieClip.attachMovie.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Implementation](../../../flashVM/src/standard/movieclip_attachment.inc#L20) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#createEmptyMovieClip%28%29)
