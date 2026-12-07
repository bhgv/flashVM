# flash.geom.Rectangle.contains

[Русский](../ru/flash.geom.Rectangle.contains.md)

Return whether a point is inside the box. Left and top edges are included. Right and bottom edges are excluded.

## Syntax

```actionscript
contains(x:Number, y:Number):Boolean
```

## Parameters

- `x` — Horizontal point coordinate.
- `y` — Vertical point coordinate.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
trace(r.contains(10, 20)); // true
trace(r.contains(50, 20)); // false
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.containsPoint](flash.geom.Rectangle.containsPoint.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#contains%28%29)
