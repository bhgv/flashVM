# flash.geom.Point.normalize

[Русский](../ru/flash.geom.Point.normalize.md)

Scale this point's vector from the origin to the requested length. Use a vector with nonzero length to preserve its direction.

## Syntax

```actionscript
normalize(length:Number):Void
```

## Parameters

- `length` — Target vector length in pixels.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var p = flash.geom.Point(2, 3);
var v = flash.geom.Point(3, 4);
v.normalize(10);
trace(v.x); // 6
```

## See also

[flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#normalize%28%29)
