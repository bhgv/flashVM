# flash.geom.ColorTransform.alphaOffset

[Русский](../ru/flash.geom.ColorTransform.alphaOffset.md)

The amount added after scaling for the alpha channel.

## Syntax

```actionscript
alphaOffset:Number
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var color = flash.geom.ColorTransform();
color.alphaOffset = 30;
trace(color.alphaOffset); // 30
```

## See also

[flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.ColorTransform.rgb](flash.geom.ColorTransform.rgb.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html#alphaOffset)
