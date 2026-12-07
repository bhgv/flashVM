# flash.geom.Rectangle.bottomRight

[Русский](../ru/flash.geom.Rectangle.bottomRight.md)

Bottom-right corner as a Point. Assign a Point to update width and height at the current origin.

## Syntax

```actionscript
bottomRight:Point
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.bottomRight = flash.geom.Point(55, 60);
trace(r.height); // 40
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.topLeft](flash.geom.Rectangle.topLeft.md) · [flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#bottomRight)
