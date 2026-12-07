# flash.geom.Matrix.invert

[Русский](../ru/flash.geom.Matrix.invert.md)

Replace the matrix with the reverse mapping. Use a nonsingular matrix with determinant `a*d - b*c` different from zero.

## Syntax

```actionscript
invert():Void
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
m.invert();
trace(m.tx); // -10
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.identity](flash.geom.Matrix.identity.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#invert%28%29)
