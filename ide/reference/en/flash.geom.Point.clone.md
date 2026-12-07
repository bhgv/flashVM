# flash.geom.Point.clone

[Русский](../ru/flash.geom.Point.clone.md)

Return a new Point with the same coordinates.

## Syntax

```actionscript
clone():Point
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
trace(p.clone().equals(p)); // true
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#clone%28%29)
