# flash.geom.Rectangle.clone

[Русский](../ru/flash.geom.Rectangle.clone.md)

Return an independent copy of the position and size.

## Syntax

```actionscript
clone():Rectangle
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
var copy = r.clone();
copy.x = 0;
trace(r.x); // 10
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#clone%28%29)
