# flash.geom.ColorTransform.concat

[Русский](../ru/flash.geom.ColorTransform.concat.md)

Compose the supplied transform followed by this transform and store the result here. For one channel the new multiplier is a.multiplier × b.multiplier and the new offset is a.offset + a.multiplier × b.offset, where a is the receiver.

## Syntax

```actionscript
concat(second:ColorTransform):Void
```

## Parameters

- `second` — Color transform applied to the channel before the receiver.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- The FlashVM implementation dates to [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). It is available in SWF 8 in both the standalone player and the player paired with DisVM.

## Example

```actionscript
var color = flash.geom.ColorTransform();
color.redMultiplier = 1 / 2;
var second = flash.geom.ColorTransform();
second.redOffset = 40;
color.concat(second);
trace(color.redOffset); // 20
```

## See also

[flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html#concat%28%29)
