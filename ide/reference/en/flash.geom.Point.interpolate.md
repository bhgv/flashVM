# flash.geom.Point.interpolate

[Русский](../ru/flash.geom.Point.interpolate.md)

Compute pt2 + f × (pt1 − pt2) component by component and return a new Point. Fractions between zero and one stay on the segment.

## Syntax

```actionscript
interpolate(pt1:Point, pt2:Point, f:Number):Point
```

## Parameters

- `pt1` — Result at f = 1.
- `pt2` — Result at f = 0.
- `f` — Interpolation factor toward pt1.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
var q = flash.geom.Point(10, 3);
trace(flash.geom.Point.interpolate(p, q, 1 / 4).x); // 8
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#interpolate%28%29)
