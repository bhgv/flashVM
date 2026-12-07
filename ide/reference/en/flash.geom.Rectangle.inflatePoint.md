# flash.geom.Rectangle.inflatePoint

[Русский](../ru/flash.geom.Rectangle.inflatePoint.md)

Move opposite edges by equal amounts, preserving the center. Positive amounts expand the box. Negative amounts shrink it. Read dx and dy from pt.x and pt.y as in inflate.

## Syntax

```actionscript
inflatePoint(pt:Point):Void
```

## Parameters

- `pt` — Signed amounts along X and Y in pixels.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.inflatePoint(flash.geom.Point(3, 5));
trace(r.width); // 46
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.inflate](flash.geom.Rectangle.inflate.md) · [flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#inflatePoint%28%29)
