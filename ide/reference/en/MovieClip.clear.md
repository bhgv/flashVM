# MovieClip.clear

[Русский](../ru/MovieClip.clear.md)

Erase the clip's script-drawn paths and reset its path styles and pen.

## Syntax

```actionscript
clip.clear():Void
```

## Result and errors

Returns no value. Child clips, attached bitmaps and authored display objects retain their slots. To detach a child, call its removal method or replace its depth.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Paint a rectangle and clear it. An empty clip has zero width. Output shows `0`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
clip.clear();
trace(clip._width);
```

[MovieClip](MovieClip.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [MovieClip.removeMovieClip](MovieClip.removeMovieClip.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Implementation](../../../flashVM/src/standard/movieclip_pen_commands.inc#L272) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#clear%28%29)
