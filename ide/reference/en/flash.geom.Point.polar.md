# flash.geom.Point.polar

[Русский](../ru/flash.geom.Point.polar.md)

Create the point at distance len from the origin and angle from the positive X axis.

## Syntax

```actionscript
polar(len:Number, angle:Number):Point
```

## Parameters

- `len` — Distance in pixels.
- `angle` — Angle in radians.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
trace(flash.geom.Point.polar(10, 0).x); // 10
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#polar%28%29)
