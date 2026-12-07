# flash.geom.Transform.matrix

[Русский](../ru/flash.geom.Transform.matrix.md)

Read a copy of the clip's local matrix. Assign the matrix back after editing it to change the clip.

## Syntax

```actionscript
matrix:Matrix
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.36](../../../flashVM/doc/TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
var m = t.matrix;
m.translate(10, 0);
t.matrix = m;
```

## See also

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Transform.concatenatedMatrix](flash.geom.Transform.concatenatedMatrix.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#matrix)
