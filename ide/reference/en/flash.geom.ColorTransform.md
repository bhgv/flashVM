# flash.geom.ColorTransform

[Русский](../ru/flash.geom.ColorTransform.md)

Remap the red, green, blue and alpha channels independently using channel × multiplier + offset. With no arguments each multiplier is 1 and each offset is 0. Rendering clamps the output channel to its display range.

## Syntax

```actionscript
ColorTransform([redMultiplier:Number], [greenMultiplier:Number], [blueMultiplier:Number], [alphaMultiplier:Number], [redOffset:Number], [greenOffset:Number], [blueOffset:Number], [alphaOffset:Number])
```

## Parameters

- `redMultiplier` — The scale applied before the offset for the red channel.
- `greenMultiplier` — The scale applied before the offset for the green channel.
- `blueMultiplier` — The scale applied before the offset for the blue channel.
- `alphaMultiplier` — The scale applied before the offset for the alpha channel.
- `redOffset` — The amount added after scaling for the red channel.
- `greenOffset` — The amount added after scaling for the green channel.
- `blueOffset` — The amount added after scaling for the blue channel.
- `alphaOffset` — The amount added after scaling for the alpha channel.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

The FlashVM compiler accepts the class factory shown here. In classic ActionScript, use `new flash.geom.ColorTransform(...)`.

```actionscript
var color = flash.geom.ColorTransform();
color.alphaMultiplier = 1 / 2;
var clip = _root.createEmptyMovieClip("tinted", 1);
clip.transform.colorTransform = color;
```

## See also

[flash.geom.ColorTransform.rgb](flash.geom.ColorTransform.rgb.md) · [flash.geom.ColorTransform.concat](flash.geom.ColorTransform.concat.md) · [flash.geom.Transform.colorTransform](flash.geom.Transform.colorTransform.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html) · [Learning ActionScript 2.0 in Flash](https://open-flash.github.io/mirrors/learning-as2.pdf#page=572)
