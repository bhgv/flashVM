# flash.display.BitmapData.noise

[Русский](../ru/flash.display.BitmapData.noise.md)

Fill the image with deterministic pseudorandom pixel values. The same seed and parameters reproduce the same bitmap.

## Syntax

```actionscript
image.noise(randomSeed:Number, [low:Number = 0], [high:Number = 255], [channelOptions:Number = 7], [grayScale:Boolean = false]):Void
```

## Parameters

- `randomSeed` — Seed converted to a signed 32-bit integer. Each call initializes a separate generator.
- `low, high` — Inclusive byte interval, default 0–255. FlashVM reads the low byte of each bound and raises `high` to `low` when required.
- `channelOptions` — Bit flags red 1, green 2, blue 4, alpha 8. The default 7 selects RGB. Unselected RGB channels become 0, with alpha 255 unless it is selected on a transparent buffer.
- `grayScale` — True uses one shared gray sample for RGB and an independent selected alpha sample. Default false.

## Result and errors

Returns no value on success. FlashVM's own generator leaves Math.random state independent. A closed bitmap gives −1.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Fix both bounds at 36. Every pixel has RGB `0x242424`. Output shows `2368548`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.noise(41, 36, 36, 7, true);
trace(image.getPixel(0, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.perlinNoise](flash.display.BitmapData.perlinNoise.md) · [flash.display.BitmapData.threshold](flash.display.BitmapData.threshold.md) · [Provider guide](../../../flashVM/doc/BITMAP_NOISE.md) · [Implementation](../../../flashVM/src/standard/bitmap_ops.cpp#L894) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#noise%28%29)
