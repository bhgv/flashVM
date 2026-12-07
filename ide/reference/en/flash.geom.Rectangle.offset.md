# flash.geom.Rectangle.offset

[Русский](../ru/flash.geom.Rectangle.offset.md)

Translate the box without changing its size.

## Syntax

```actionscript
offset(dx:Number, dy:Number):Void
```

## Parameters

- `dx` — Horizontal amount in pixels.
- `dy` — Vertical amount in pixels.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.offset(3, 5);
trace(r.x); // 13
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.offsetPoint](flash.geom.Rectangle.offsetPoint.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#offset%28%29)
