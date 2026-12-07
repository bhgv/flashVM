# flash.geom.Matrix

[Русский](../ru/flash.geom.Matrix.md)

Store a two-dimensional affine transformation. Given a point `(x, y)`, the output is `(a*x + c*y + tx, b*x + d*y + ty)`. Use an empty constructor for the identity or supply all six values for an explicit mapping.

## Syntax

```actionscript
Matrix([a:Number], [b:Number], [c:Number], [d:Number], [tx:Number], [ty:Number])
```

## Parameters

- `a` — Contribution of X to the output X. Identity value is 1.
- `b` — Contribution of X to the output Y. Identity value is 0.
- `c` — Contribution of Y to the output X. Identity value is 0.
- `d` — Contribution of Y to the output Y. Identity value is 1.
- `tx` — Horizontal translation in pixels.
- `ty` — Vertical translation in pixels.

![A point moves from (2, 3) to (12, 7)](../images/matrix-translation.svg)

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

The FlashVM compiler accepts the class factory shown here. In classic ActionScript, use `new flash.geom.Matrix(...)`.

```actionscript
var m = flash.geom.Matrix();
var p = flash.geom.Point(2, 3);
m.translate(10, 4);
trace(m.transformPoint(p).x); // 12
```

## See also

[flash.geom.Matrix.concat](flash.geom.Matrix.concat.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [flash.geom.Matrix.deltaTransformPoint](flash.geom.Matrix.deltaTransformPoint.md) · [flash.geom.Transform](flash.geom.Transform.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html) · [Learning ActionScript 2.0 in Flash](https://open-flash.github.io/mirrors/learning-as2.pdf#page=384)
