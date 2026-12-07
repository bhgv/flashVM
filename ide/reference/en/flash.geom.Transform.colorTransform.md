# flash.geom.Transform.colorTransform

[Русский](../ru/flash.geom.Transform.colorTransform.md)

Read a copy of the local color transform. Assign a ColorTransform to change the clip.

## Syntax

```actionscript
colorTransform:ColorTransform
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.36](../../../flashVM/doc/TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
var color = t.colorTransform;
color.alphaMultiplier = 1 / 2;
t.colorTransform = color;
```

## See also

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.Transform.concatenatedColorTransform](flash.geom.Transform.concatenatedColorTransform.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#colorTransform)
