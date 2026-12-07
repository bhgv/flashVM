# flash.geom.Rectangle.topLeft

[Русский](../ru/flash.geom.Rectangle.topLeft.md)

Top-left corner as a Point. Assign a Point to move both edges while preserving the bottom-right corner.

## Syntax

```actionscript
topLeft:Point
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.topLeft = flash.geom.Point(15, 25);
trace(r.width); // 35
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.bottomRight](flash.geom.Rectangle.bottomRight.md) · [flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#topLeft)
