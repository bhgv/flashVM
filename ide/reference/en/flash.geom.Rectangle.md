# flash.geom.Rectangle

[Русский](../ru/flash.geom.Rectangle.md)

Describe an axis-aligned box with its position and size in pixels. An empty constructor gives zero for all four fields. The box is empty when its width or height is zero or negative.

## Syntax

```actionscript
Rectangle(x:Number, y:Number, width:Number, height:Number)
```

## Parameters

- `x` — Left edge in pixels.
- `y` — Top edge in pixels.
- `width` — Horizontal size in pixels.
- `height` — Vertical size in pixels.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

The FlashVM compiler accepts the class factory shown here. In classic ActionScript, use `new flash.geom.Rectangle(...)`.

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
trace(r.right); // 50
trace(r.bottom); // 50
```

## See also

[flash.geom.Rectangle.contains](flash.geom.Rectangle.contains.md) · [flash.geom.Rectangle.intersection](flash.geom.Rectangle.intersection.md) · [flash.geom.Rectangle.union](flash.geom.Rectangle.union.md) · [flash.geom.Rectangle.isEmpty](flash.geom.Rectangle.isEmpty.md) · [flash.geom.Transform](flash.geom.Transform.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html)
