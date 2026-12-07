# flash.geom.Rectangle.size

[Русский](../ru/flash.geom.Rectangle.size.md)

Width and height as the x and y of a Point. Assign a Point to resize the box at its current origin.

## Syntax

```actionscript
size:Point
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.size = flash.geom.Point(80, 60);
trace(r.height); // 60
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.width](flash.geom.Rectangle.width.md) · [flash.geom.Rectangle.height](flash.geom.Rectangle.height.md) · [flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#size)
