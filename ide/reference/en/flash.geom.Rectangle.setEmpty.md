# flash.geom.Rectangle.setEmpty

[Русский](../ru/flash.geom.Rectangle.setEmpty.md)

Set x, y, width and height to zero.

## Syntax

```actionscript
setEmpty():Void
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.setEmpty();
trace(r.isEmpty()); // true
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.isEmpty](flash.geom.Rectangle.isEmpty.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#setEmpty%28%29)
