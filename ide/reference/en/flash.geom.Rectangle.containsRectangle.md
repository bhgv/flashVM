# flash.geom.Rectangle.containsRectangle

[Русский](../ru/flash.geom.Rectangle.containsRectangle.md)

Test whether the supplied box is entirely inside this box. A contained box can share an edge.

## Syntax

```actionscript
containsRectangle(rect:Rectangle):Boolean
```

## Parameters

- `rect` — Rectangle in the same coordinate system.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
var other = flash.geom.Rectangle(30, 25, 30, 20);
trace(r.containsRectangle(other)); // false
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.contains](flash.geom.Rectangle.contains.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#containsRectangle%28%29)
