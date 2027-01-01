# MovieClip.duplicateMovieClip

[Русский](../ru/MovieClip.duplicateMovieClip.md)

Make a sibling instance under the same parent. The duplicate starts at frame 1 with a separate playhead and a copy of the supported display state and drawing paths.

## Syntax

```actionscript
clip.duplicateMovieClip(name:String, depth:Number, [initObject:Object]):MovieClip
```

## Parameters

- `name` — Instance name on the parent. Use a unique string without a NUL character.
- `depth` — Integer child depth in this parent, from −16384 through 1048575 in FlashVM. Use nonnegative depths for dynamically managed artwork.
- `initObject` — Optional object whose enumerable properties are applied to the new clip before its registered constructor. Primitive values are ignored.

## Result and errors

Returns the duplicate, or undefined if the source is detached or top-level. Script variables and dynamically placed children should be initialized separately. Later vector drawing and clearing are independent; live textures used as fills can still be shared.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Duplicate a drawn rectangle, move it right, and clear the original. The trace shows `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var copy = clip.duplicateMovieClip("copy", 11);
copy._x = 50;
clip.clear();
trace(copy._width);
```

[MovieClip](MovieClip.md) · [MovieClip.attachMovie](MovieClip.attachMovie.md) · [MovieClip.clear](MovieClip.clear.md) · [MovieClip.removeMovieClip](MovieClip.removeMovieClip.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DUPLICATE.md) · [Implementation](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L163) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#duplicateMovieClip%28%29)
