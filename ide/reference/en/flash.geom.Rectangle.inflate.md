# flash.geom.Rectangle.inflate

[Русский](../ru/flash.geom.Rectangle.inflate.md)

Move opposite edges by equal amounts, preserving the center. Positive amounts expand the box. Negative amounts shrink it.

## Syntax

```actionscript
inflate(dx:Number, dy:Number):Void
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
r.inflate(3, 5);
trace(r.width); // 46
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.inflatePoint](flash.geom.Rectangle.inflatePoint.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#inflate%28%29)
