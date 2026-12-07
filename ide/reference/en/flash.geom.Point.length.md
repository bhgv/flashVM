# flash.geom.Point.length

[Русский](../ru/flash.geom.Point.length.md)

Read the distance from the origin to this point in pixels.

## Syntax

```actionscript
length:Number
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
var v = flash.geom.Point(3, 4);
trace(v.length); // 5
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#length)
