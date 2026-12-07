# flash.geom.Point.equals

[Русский](../ru/flash.geom.Point.equals.md)

Compare both coordinates of two points.

## Syntax

```actionscript
equals(toCompare:Object):Boolean
```

## Parameters

- `toCompare` — Point to compare.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
trace(p.equals(flash.geom.Point(2, 3))); // true
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#equals%28%29)
