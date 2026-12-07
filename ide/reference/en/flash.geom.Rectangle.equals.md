# flash.geom.Rectangle.equals

[Русский](../ru/flash.geom.Rectangle.equals.md)

Return true if the other Rectangle has the same x, y, width and height.

## Syntax

```actionscript
equals(toCompare:Object):Boolean
```

## Parameters

- `toCompare` — Rectangle in the same coordinate system.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
trace(r.equals(r.clone())); // true
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.clone](flash.geom.Rectangle.clone.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#equals%28%29)
