# flash.geom.Rectangle.intersects

[Русский](../ru/flash.geom.Rectangle.intersects.md)

Return true if the boxes overlap with positive area. A shared edge alone has zero area.

## Syntax

```actionscript
intersects(toIntersect:Rectangle):Boolean
```

## Parameters

- `toIntersect` — Rectangle in the same coordinate system.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
var other = flash.geom.Rectangle(30, 25, 30, 20);
trace(r.intersects(other)); // true
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.intersection](flash.geom.Rectangle.intersection.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#intersects%28%29)
