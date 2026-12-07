# flash.geom.Point.subtract

[Русский](../ru/flash.geom.Point.subtract.md)

Subtract the supplied point component by component and return the displacement as a new Point.

## Syntax

```actionscript
subtract(v:Point):Point
```

## Parameters

- `v` — Point to subtract.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
trace(p.subtract(flash.geom.Point(1, 1)).x); // 1
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#subtract%28%29)
