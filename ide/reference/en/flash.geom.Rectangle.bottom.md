# flash.geom.Rectangle.bottom

[Русский](../ru/flash.geom.Rectangle.bottom.md)

Bottom edge, computed as y + height. Setting it updates the height and preserves y.

## Syntax

```actionscript
bottom:Number
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.bottom = 60;
trace(r.height); // 40
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.top](flash.geom.Rectangle.top.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#bottom)
