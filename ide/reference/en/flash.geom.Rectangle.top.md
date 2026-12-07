# flash.geom.Rectangle.top

[Русский](../ru/flash.geom.Rectangle.top.md)

Top edge. Setting it moves the top edge and preserves the bottom edge.

## Syntax

```actionscript
top:Number
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.top = 25;
trace(r.height); // 25
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.bottom](flash.geom.Rectangle.bottom.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#top)
