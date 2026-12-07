# flash.geom.Matrix.rotate

[Русский](../ru/flash.geom.Matrix.rotate.md)

Rotate the output of the current transformation around the coordinate origin, including its translation.

## Syntax

```actionscript
rotate(angle:Number):Void
```

## Parameters

- `angle` — Clockwise rotation in radians in stage coordinates with Y pointing down.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.rotate(Math.PI / 2);
trace(Math.round(m.b)); // 1
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.concat](flash.geom.Matrix.concat.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#rotate%28%29)
