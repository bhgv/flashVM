# flash.geom.Rectangle.left

[Русский](../ru/flash.geom.Rectangle.left.md)

Left edge. Setting it moves the left edge and preserves the right edge.

## Syntax

```actionscript
left:Number
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.left = 15;
trace(r.width); // 35
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.right](flash.geom.Rectangle.right.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#left)
