# MovieClip.lineStyle

[Русский](../ru/MovieClip.lineStyle.md)

Set the stroke for subsequent drawing. A later call replaces the current stroke, while completed paths retain their styles.

## Syntax

```actionscript
clip.lineStyle([thickness:Number], [rgb:Number = 0], [alpha:Number = 100], [pixelHinting:Boolean = false], [noScale:String = "normal"], [capsStyle:String = "round"], [jointStyle:String = "round"], [miterLimit:Number = 3]):Void
```

## Parameters

- `thickness` — Width in pixels, clamped to 0–255. Zero is a one-device-pixel hairline. Omit it or pass undefined to turn the stroke off.
- `rgb` — Packed `0xRRGGBB` color, black by default.
- `alpha` — Opacity in percent, clamped to 0–100, default 100.
- `pixelHinting` — SWF 8 option that aligns the rendered stroke with the pixel grid, false by default.
- `noScale` — SWF 8 width scaling mode: `normal` (default), `none`, `horizontal` or `vertical`.
- `capsStyle` — SWF 8 endpoint style: `round` (default), `none` or `square`.
- `jointStyle` — SWF 8 corner style: `round` (default), `bevel` or `miter`.
- `miterLimit` — For `miter`, limit the corner extension in half-widths. Clamped to 1–255, default 3. Other joins ignore it.

## Result and errors

Returns no value. Unknown SWF 8 option strings and nonfinite numeric arguments fail before a new stroke is published. Loaded SWF through version 7 uses the first three arguments; the extended options are available from SWF 8.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Draw a 4-pixel line, turn off the stroke for future paths, then inspect the segment geometry. Output shows `48`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.lineStyle(4, 3434393, 100, true, "normal", "square", "bevel");
clip.moveTo(8, 8);
clip.lineTo(48, 8);
clip.lineStyle();
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.lineGradientStyle](MovieClip.lineGradientStyle.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [MovieClip.getRect](MovieClip.getRect.md) · [MovieClip.lineTo](MovieClip.lineTo.md) · [Provider guide](../../../flashVM/doc/SCRIPT_STROKE_STYLES.md) · [Implementation](../../../flashVM/src/standard/movieclip_pen_styles.inc#L121) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#lineStyle%28%29)
