# flash.geom.Transform.pixelBounds

[Русский](../ru/flash.geom.Transform.pixelBounds.md)

Read the clip's stage-space bounding rectangle in pixels. FlashVM rounds outwards so the returned integer bounds enclose the clip. This property is read-only.

## Syntax

```actionscript
pixelBounds:Rectangle
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.36](../../../flashVM/doc/TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
var bounds = t.pixelBounds;
trace(bounds.width);
```

## See also

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Transform.concatenatedMatrix](flash.geom.Transform.concatenatedMatrix.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#pixelBounds)
