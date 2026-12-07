# flash.geom.Transform.concatenatedColorTransform

[Русский](../ru/flash.geom.Transform.concatenatedColorTransform.md)

Read the combined color transform including ancestors. This property is read-only.

## Syntax

```actionscript
concatenatedColorTransform:ColorTransform
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.36](../../../flashVM/doc/TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
trace(t.concatenatedColorTransform.alphaMultiplier);
```

## See also

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.Transform.colorTransform](flash.geom.Transform.colorTransform.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#concatenatedColorTransform)
