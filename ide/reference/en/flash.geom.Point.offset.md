# flash.geom.Point.offset

[Русский](../ru/flash.geom.Point.offset.md)

Move the point by the supplied horizontal and vertical increments.

## Syntax

```actionscript
offset(dx:Number, dy:Number):Void
```

## Parameters

- `dx` — Horizontal increment in pixels.
- `dy` — Vertical increment in pixels.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
p.offset(4, 0 - 1);
trace(p.x); // 6
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#offset%28%29)
