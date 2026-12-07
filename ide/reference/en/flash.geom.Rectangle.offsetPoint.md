# flash.geom.Rectangle.offsetPoint

[Русский](../ru/flash.geom.Rectangle.offsetPoint.md)

Translate the box without changing its size. Read dx and dy from pt.x and pt.y as in offset.

## Syntax

```actionscript
offsetPoint(pt:Point):Void
```

## Parameters

- `pt` — Signed amounts along X and Y in pixels.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.offsetPoint(flash.geom.Point(3, 5));
trace(r.x); // 13
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.offset](flash.geom.Rectangle.offset.md) · [flash.geom.Point](flash.geom.Point.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#offsetPoint%28%29)
