# flash.geom.Rectangle.right

[Русский](../ru/flash.geom.Rectangle.right.md)

Right edge, computed as x + width. Setting it updates the width and preserves x.

## Syntax

```actionscript
right:Number
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.right = 60;
trace(r.width); // 50
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.left](flash.geom.Rectangle.left.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#right)
