# flash.geom.Transform

[Русский](../ru/flash.geom.Transform.md)

Access a MovieClip's spatial transformation, color transformation and rendered bounds. Use the local properties to edit the clip and the concatenated properties to inspect its relationship with the stage.

## Syntax

```actionscript
Transform(mc:MovieClip)
```

## Parameters

- `mc` — MovieClip to inspect or edit.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.36](../../../flashVM/doc/TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

The FlashVM compiler accepts the class factory shown here. In classic ActionScript, use `new flash.geom.Transform(...)`.

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
trace(t.matrix.tx);
```

## See also

[flash.geom.Transform.matrix](flash.geom.Transform.matrix.md) · [flash.geom.Transform.colorTransform](flash.geom.Transform.colorTransform.md) · [flash.geom.Transform.concatenatedMatrix](flash.geom.Transform.concatenatedMatrix.md) · [flash.geom.Transform.pixelBounds](flash.geom.Transform.pixelBounds.md) · [MovieClip.transform](MovieClip.transform.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html) · [Learning ActionScript 2.0 in Flash](https://open-flash.github.io/mirrors/learning-as2.pdf#page=572)
