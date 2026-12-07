# flash.geom.Point.add

[Русский](../ru/flash.geom.Point.add.md)

Add each component of the supplied point and return a new Point.

## Syntax

```actionscript
add(v:Point):Point
```

## Parameters

- `v` — Point or displacement to add.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
var q = flash.geom.Point(4, 5);
trace(p.add(q).x); // 6
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#add%28%29)
