# flash.geom.ColorTransform.rgb

[Русский](../ru/flash.geom.ColorTransform.rgb.md)

Read the RGB offsets as a packed color. Assigning 0xRRGGBB sets the three RGB offsets and zeros their multipliers while preserving both alpha fields.

## Syntax

```actionscript
rgb:Number
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var color = flash.geom.ColorTransform();
color.rgb = 3368601; // 0x336699
trace(color.greenOffset); // 102
```

## See also

[flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.ColorTransform.redOffset](flash.geom.ColorTransform.redOffset.md) · [flash.geom.ColorTransform.greenOffset](flash.geom.ColorTransform.greenOffset.md) · [flash.geom.ColorTransform.blueOffset](flash.geom.ColorTransform.blueOffset.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html#rgb)
