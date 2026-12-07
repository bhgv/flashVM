# flash.geom.Rectangle.isEmpty

[Русский](../ru/flash.geom.Rectangle.isEmpty.md)

Return true if width or height is zero or negative.

## Syntax

```actionscript
isEmpty():Boolean
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.width = 0;
trace(r.isEmpty()); // true
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.setEmpty](flash.geom.Rectangle.setEmpty.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#isEmpty%28%29)
