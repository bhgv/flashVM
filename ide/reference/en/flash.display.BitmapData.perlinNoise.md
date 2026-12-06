# flash.display.BitmapData.perlinNoise

[Русский](../ru/flash.display.BitmapData.perlinNoise.md)

Generate repeatable gradient noise for textures, clouds or displacement maps. Successive octaves add detail at finer scales.

## Syntax

```actionscript
image.perlinNoise(baseX:Number, baseY:Number, numOctaves:Number, randomSeed:Number, stitch:Boolean, fractalNoise:Boolean, [channelOptions:Number = 7], [grayScale:Boolean = false], [offsets:Array]):Void
```

## Parameters

- `baseX, baseY` — Base wavelength in pixels for each axis. A zero value disables the corresponding frequency.
- `numOctaves` — Number of octave layers. Each successive layer doubles its frequency and halves its amplitude. FlashVM admits up to sixteen octaves.
- `randomSeed` — Signed 32-bit pattern seed independent of Math.random.
- `stitch` — True requests a lattice adjusted for repeating tiles at the image edges.
- `fractalNoise` — True adds signed samples across octaves; false adds their absolute values to make turbulence.
- `channelOptions` — Channel flags, default 7 for RGB. Use 1 red, 2 green, 4 blue and 8 alpha.
- `grayScale` — Optional true shares one texture plane across RGB. Defaults to false.
- `offsets` — Optional array-like per-octave Points, in pixels, to shift samples. Missing offsets are zero.

## Result and errors

Returns no value on success. Output is deterministic within FlashVM's gradient model. Opaque targets retain alpha 255; out-of-range or malformed options follow the native admission checks in the guide.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Generate the same texture on two independent buffers and compare a sample. Output shows `true`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var other = image.clone();
image.perlinNoise(4, 4, 2, 23, false, true);
other.perlinNoise(4, 4, 2, 23, false, true);
trace(!(image.getPixel(2, 1) - other.getPixel(2, 1)));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.noise](flash.display.BitmapData.noise.md) · [DisplacementMapFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html) · [Provider guide](../../../flashVM/doc/BITMAP_PERLIN.md) · [Implementation](../../../flashVM/src/standard/bitmap_perlin.cpp#L224) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#perlinNoise%28%29)
