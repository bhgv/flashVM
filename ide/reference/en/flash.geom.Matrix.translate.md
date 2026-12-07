# flash.geom.Matrix.translate

[Русский](../ru/flash.geom.Matrix.translate.md)

Add offsets to tx and ty. The four linear coefficients keep their values.

## Syntax

```actionscript
translate(tx:Number, ty:Number):Void
```

## Parameters

- `tx` — Horizontal translation in pixels.
- `ty` — Vertical translation in pixels.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
trace(m.tx); // 10
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.tx](flash.geom.Matrix.tx.md) · [flash.geom.Matrix.ty](flash.geom.Matrix.ty.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#translate%28%29)
