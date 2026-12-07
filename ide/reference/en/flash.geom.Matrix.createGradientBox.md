# flash.geom.Matrix.createGradientBox

[Русский](../ru/flash.geom.Matrix.createGradientBox.md)

Build the matrix for a gradient fitted to a box. The player scales its 1638.4-unit gradient coordinate span to the requested width and height and puts the gradient origin at the box center.

## Syntax

```actionscript
createGradientBox(width:Number, height:Number, [rotation:Number], [tx:Number], [ty:Number]):Void
```

## Parameters

- `width` — Box width in pixels.
- `height` — Box height in pixels.
- `rotation` — Clockwise rotation in radians in stage coordinates with Y pointing down. Defaults to zero.
- `tx` — Left edge of the box in pixels, default 0.
- `ty` — Top edge of the box in pixels, default 0.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var m = flash.geom.Matrix();
m.createGradientBox(160, 80, 0, 10, 20);
trace(m.tx); // 90
trace(m.ty); // 60
```

## See also

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.createBox](flash.geom.Matrix.createBox.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#createGradientBox%28%29)
