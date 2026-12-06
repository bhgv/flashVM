# flash.display.BitmapData.hitTest

[Русский](../ru/flash.display.BitmapData.hitTest.md)

Check pixel-alpha overlap in a shared pixel space. Use this to distinguish transparent padding from actual bitmap content.

## Syntax

```actionscript
image.hitTest(firstPoint:Point, firstAlphaThreshold:Number, secondObject:Object, [secondBitmapPoint:Point], [secondAlphaThreshold:Number = 1]):Boolean
```

## Parameters

- `firstPoint` — Position of the first bitmap's upper-left corner in the shared coordinate space.
- `firstAlphaThreshold` — Minimum accepted alpha, 0–255. In the point form FlashVM treats 0 as 1.
- `secondObject` — A Point, Rectangle, BitmapData or object exposing the corresponding geometry fields. Rectangle right and bottom edges are exclusive.
- `secondBitmapPoint` — Shared-space position of the second bitmap's upper-left corner, required with a BitmapData comparison.
- `secondAlphaThreshold` — Minimum accepted alpha of the second bitmap, 0–255, default 1.

## Result and errors

Returns a Boolean for valid inputs. FlashVM can return −1 for an invalid receiver, −2 for the first point, −3 for the comparison object, or −4 for the second bitmap point. The comparison uses the image positions in the shared bitmap pixel space.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Move the image origin to (10, 20) and test the opaque pixel at (11, 21). Output shows `true`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.setPixel32(1, 1, 255 * 16777216 + 16711680);
var origin = flash.geom.Point(10, 20);
var probe = flash.geom.Point(11, 21);
trace(image.hitTest(origin, 1, probe));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel32](flash.display.BitmapData.getPixel32.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [flash.display.BitmapData.getColorBoundsRect](flash.display.BitmapData.getColorBoundsRect.md) · [Provider guide](../../../flashVM/doc/BITMAP_HIT_TEST.md) · [Implementation](../../../flashVM/src/standard/bitmap_ops.cpp#L685) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#hitTest%28%29)
