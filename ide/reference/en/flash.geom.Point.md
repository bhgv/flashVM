# flash.geom.Point

[Русский](../ru/flash.geom.Point.md)

A pair of coordinates in pixels. Use it for positions and displacements.

## Syntax

```actionscript
Point(x:Number, y:Number)
```

## Parameters

- `x` — Horizontal coordinate, 0 when omitted.
- `y` — Vertical coordinate, 0 when omitted.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

The FlashVM compiler accepts the class factory shown here. In classic ActionScript, use `new flash.geom.Point(...)`.

```actionscript
var p = flash.geom.Point(2, 3);
trace(p.x); // 2
```

## See also

[flash.geom.Point.offset](flash.geom.Point.offset.md) · [flash.geom.Point.distance](flash.geom.Point.distance.md) · [flash.geom.Point.interpolate](flash.geom.Point.interpolate.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html)
