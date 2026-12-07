# flash.geom.Matrix.createBox

[Русский](../ru/flash.geom.Matrix.createBox.md)

Replace the coefficients with a rotation, axis scales and a final translation.

## Syntax

```actionscript
createBox(scaleX:Number, scaleY:Number, [rotation:Number], [tx:Number], [ty:Number]):Void
```

## Parameters

- `scaleX` — Multiplier along the horizontal axis.
- `scaleY` — Multiplier along the vertical axis.
- `rotation` — Clockwise rotation in radians in stage coordinates with Y pointing down. Defaults to zero.
- `tx` — Horizontal translation in pixels.
- `ty` — Vertical translation in pixels.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.createBox(2, 3, 0, 40, 50);
trace(m.a); // 2
trace(m.tx); // 40
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.createGradientBox](flash.geom.Matrix.createGradientBox.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#createBox%28%29)
