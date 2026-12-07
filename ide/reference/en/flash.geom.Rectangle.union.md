# flash.geom.Rectangle.union

[Русский](../ru/flash.geom.Rectangle.union.md)

Return a new axis-aligned box enclosing both inputs. It can cover points outside both inputs.

## Syntax

```actionscript
union(toUnion:Rectangle):Rectangle
```

## Parameters

- `toUnion` — Rectangle in the same coordinate system.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.34](../../../flashVM/doc/RECTANGLE.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
var other = flash.geom.Rectangle(30, 25, 30, 20);
trace(r.union(other).width); // 50
```

## See also

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.intersection](flash.geom.Rectangle.intersection.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#union%28%29)
