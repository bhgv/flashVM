# flash.geom.Matrix.transformPoint

[Русский](../ru/flash.geom.Matrix.transformPoint.md)

Return a new point after applying all six coefficients, including translation.

## Syntax

```actionscript
transformPoint(pt:Point):Point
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
trace(m.transformPoint(p).x); // 12
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.deltaTransformPoint](flash.geom.Matrix.deltaTransformPoint.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#transformPoint%28%29)
