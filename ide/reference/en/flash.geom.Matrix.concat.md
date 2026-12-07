# flash.geom.Matrix.concat

[Русский](../ru/flash.geom.Matrix.concat.md)

Replace this matrix by the composition that applies this matrix first and the supplied matrix second. Order matters for translations, rotations and scales.

## Syntax

```actionscript
concat(m:Matrix):Void
```

## Parameters

- `m` — Transformation applied second.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 0);
var second = flash.geom.Matrix();
second.scale(2, 2);
m.concat(second);
trace(m.tx); // 20
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#concat%28%29)
