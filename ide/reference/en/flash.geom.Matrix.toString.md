# flash.geom.Matrix.toString

[Русский](../ru/flash.geom.Matrix.toString.md)

Return a diagnostic string with the six field values.

## Syntax

```actionscript
toString():String
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
trace(m.toString());
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#toString%28%29)
