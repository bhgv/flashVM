# flash.geom.Transform.concatenatedMatrix

[Русский](../ru/flash.geom.Transform.concatenatedMatrix.md)

Read the matrix from clip-local coordinates to stage coordinates with parent transformations included. This property is read-only.

## Syntax

```actionscript
concatenatedMatrix:Matrix
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.36](../../../flashVM/doc/TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
var p = flash.geom.Point(0, 0);
trace(t.concatenatedMatrix.transformPoint(p).x);
```

## See also

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [flash.geom.Transform.matrix](flash.geom.Transform.matrix.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#concatenatedMatrix)
