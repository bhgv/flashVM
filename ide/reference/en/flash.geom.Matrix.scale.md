# flash.geom.Matrix.scale

[Русский](../ru/flash.geom.Matrix.scale.md)

Scale the output coordinates along X and Y, including the translation already stored in the matrix.

## Syntax

```actionscript
scale(sx:Number, sy:Number):Void
```

## Parameters

- `sx` — Multiplier along the horizontal axis.
- `sy` — Multiplier along the vertical axis.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
m.scale(2, 3);
trace(m.tx); // 20
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.concat](flash.geom.Matrix.concat.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#scale%28%29)
