# MovieClip.scale9Grid

[Русский](../ru/MovieClip.scale9Grid.md)

Defines a nine-slice center in local pixels. Scaling distributes the remaining size through the center and side strips, preserving corner sizes while space allows.

## Syntax

```actionscript
clip.scale9Grid:Rectangle
```

## Result and errors

Assign a rectangle with numeric `x`, `y`, `width` and `height`. FlashVM copies it; reads return a fresh Rectangle or null. Null clears the instance grid. Drawing the sliced result uses raster composition.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `28`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var grid = [];
grid.x = 6;
grid.y = 6;
grid.width = 28;
grid.height = 8;
clip.scale9Grid = grid;
clip._xscale = 200;
var center = clip.scale9Grid;
trace(center.width);
```

[MovieClip](MovieClip.md) · [MovieClip._xscale](MovieClip._xscale.md) · [MovieClip._yscale](MovieClip._yscale.md) · [MovieClip.transform](MovieClip.transform.md) · [Provider guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Implementation](../../../flashVM/src/standard/movieclip_prototype_entry.inc#L77) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#scale9Grid)
