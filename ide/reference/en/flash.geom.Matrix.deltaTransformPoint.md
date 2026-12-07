# flash.geom.Matrix.deltaTransformPoint

[Русский](../ru/flash.geom.Matrix.deltaTransformPoint.md)

Transform a displacement vector with only the linear coefficients. Return a new Point.

## Syntax

```actionscript
deltaTransformPoint(pt:Point):Point
```

## Parameters

- `pt` — Input point with X and Y coordinates.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
var p = flash.geom.Point(2, 3);
m.translate(10, 4);
trace(m.deltaTransformPoint(p).x); // 2
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#deltaTransformPoint%28%29)
