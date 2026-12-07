# flash.geom.Matrix.identity

[Русский](../ru/flash.geom.Matrix.identity.md)

Reset the diagonal to one and all remaining coefficients to zero.

## Syntax

```actionscript
identity():Void
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
m.identity();
trace(m.tx); // 0
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#identity%28%29)
