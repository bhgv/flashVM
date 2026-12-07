# flash.geom.Matrix.clone

[Русский](../ru/flash.geom.Matrix.clone.md)

Return an independent copy of the six coefficients.

## Syntax

```actionscript
clone():Matrix
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
var copy = m.clone();
copy.tx = 20;
trace(m.tx); // 0
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#clone%28%29)
