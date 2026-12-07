# flash.geom.Point.distance

[Русский](../ru/flash.geom.Point.distance.md)

Return the straight-line distance between two points in pixels.

## Syntax

```actionscript
distance(pt1:Point, pt2:Point):Number
```

## Parameters

- `pt1` — First endpoint.
- `pt2` — Second endpoint.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
var q = flash.geom.Point(5, 7);
trace(flash.geom.Point.distance(p, q)); // 5
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#distance%28%29)
