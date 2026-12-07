# flash.geom.Rectangle.containsPoint

[Русский](../ru/flash.geom.Rectangle.containsPoint.md)

Test a Point against the same edges as contains.

## Syntax

```actionscript
containsPoint(pt:Point):Boolean
```

## Parameters

- `pt` — Point to test in the same coordinate system as the box.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
trace(r.containsPoint(flash.geom.Point(15, 25))); // true
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.contains](flash.geom.Rectangle.contains.md) · [flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#containsPoint%28%29)
