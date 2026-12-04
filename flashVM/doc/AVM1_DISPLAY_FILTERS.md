# Apply display filters in SWF 8

[Русский](AVM1_DISPLAY_FILTERS.ru.md) · [Scene controls](SWF_SCENE_CONTROLS.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

Assign an array of `flash.filters` objects to a MovieClip, Button or TextField.
The renderer applies the array in order on the object's raster layer. The
same effect runs when the host replays a captured scene on a renderer thread.

Put a named MovieClip instance `preview` on a SWF 8 timeline. Add this
frame script to give it a green glow, then widen the glow.

```actionscript
var glow = new flash.filters.GlowFilter(0x00ff00, 1, 6, 6, 2, 1);
preview.filters = [glow];
var updated = preview.filters;
updated[0].blurX = 12;
preview.filters = updated;
```

The constructor sets color, alpha, horizontal and vertical blur, strength and
quality in that order. Both assignment and reading copy the filter values.
Change the returned objects and assign the array again to apply the edit.
Use `preview.filters = []` to clear the effects. The same operations work
with named Button and TextField instances.

The supported classes are BlurFilter, ColorMatrixFilter, ConvolutionFilter,
DropShadowFilter, GlowFilter, BevelFilter, GradientGlowFilter,
GradientBevelFilter and DisplacementMapFilter. The array contains typed copies,
including for filters from PlaceObject3 records. FlashVM reads the first
32 positions in the array. An active filter makes `cacheAsBitmap` read as
`true`. Clearing the filters restores the explicit script or timeline value.

The scene holds its own parameters, which survive graph transport. A later
timeline control can replace or clear them. The current implementation
normalizes shade options on construction, cloning and assignment.

## Reuse a rendered layer

Set `cacheAsBitmap = true` to reuse eligible display pixels across frames.
An active filter also enables reuse. FlashVM compares the copied drawing
commands, transforms, bitmap pixels and filter parameters before reusing a
layer. A bitmap or displacement map edit takes effect in the next capture.
A whole-pixel move can reuse the same pixels when the local raster and its
clipping stay the same. Scale changes and fractional movement can require
another rasterization.

A filtered layer can reuse its pixels across captures with matching nested
effects and mask coverage. Its key includes nested blending, filter settings
and mask paint inputs. The raster worker can resolve a small deferred bitmap
and compare its immutable pixels. Nested optional bitmap caches fall back to
ordinary replay.

Each context retains up to 16 layers and 8 MiB of keys and pixels. An eligible
layer uses up to 1 MiB of RGBA pixels and up to 256 KiB of input data. The
cache covers copied paths, gradients, bitmaps and text contours. Inputs that
exceed the cache limits use ordinary replay. A synchronous draw checks the copied texture budget
before starting an optional capture. Detached jobs hold the cache without any
ActionScript objects. They composite the retained source over the current
backdrop each time.

## Mask a bitmap-cached clip

In SWF 8, assign `cacheAsBitmap = true` to a mask and its target before
calling `target.setMask(mask)`. The visible target uses the mask's rendered
alpha, including opacity in fills, strokes and filtered pixels. A filter
also enables bitmap caching for its clip. A hidden mask can still supply
coverage. If the mask uses vector rendering, its fill geometry supplies the
coverage. A cached mask with an uncached target hides the target, as observed
in Flash Player 8.0.22. [ActionScript 2.0 reference](https://open-flash.github.io/mirrors/learning-as2.pdf#page=540)
· [Raster verification](../tests/raster_mask_cache.cpp)

Filters on leaf paints sample the complete source before clipping their
output to the viewport when the work plane fits the raster budget. For
example, a blurred shape outside the viewport can appear at the viewport
edge.

## Displace a bitmap

The map values in this example shift a sample one pixel horizontally.
`mapPoint` positions the map relative to the source. `componentX` and
`componentY` select red (1), green (2), blue (4) or alpha (8). Zero
disables an axis. `scaleX` and `scaleY` control the magnitude and direction.

```actionscript
var BitmapData = flash.display.BitmapData;
var Point = flash.geom.Point;
var source = new BitmapData(4, 1, false, 0xFF0000);
source.setPixel(1, 0, 0x00FF00);
var map = new BitmapData(4, 1, false, 0xC08080);
var displacement = new flash.filters.DisplacementMapFilter(
    map, new Point(0, 0), 1, 0, 4, 0, "wrap");
var target = new BitmapData(4, 1, false, 0);
target.applyFilter(source, source.rectangle, new Point(0, 0), displacement);
trace(target.getPixel(0, 0).toString(16)); // ff00
```

For a displaced sample outside the source, `wrap` repeats from the opposite
edge, `clamp` uses the nearest edge, `ignore` uses the original pixel and
`color` substitutes the filter's `color` and `alpha`. The filter copies
`mapPoint` and keeps a reference to the BitmapData map. A captured scene owns
its map pixels, so later bitmap edits appear in the next capture. On the scene,
the viewport scales the displacement independently of the object's scale.

For a display layer within the raster and scratch limits, FlashVM renders the
whole source at its original position, including pixels outside the viewport.
The offset modes use the source edges even when the viewport clips the source.
In an ordered filter list, the work area includes blur and shadow margins.
Only the visible intersection is composited. If the full work area cannot fit
the renderer's limits, FlashVM uses the viewport-sized layer.

## Apply shadows and bevels to BitmapData

`BitmapData.applyFilter()` accepts the five shade classes as well as blur,
color matrix, convolution and displacement. Shade effects require a
transparent destination, and an opaque destination returns `-6`.
Use `generateFilterRect()` to get the output rectangle for padding and
placement. Pass the destination point of the original source rectangle.
The filter can write around it, including into pixels before that point.

Flash-style pixel snapping and full Flash pixel and property parity remain open.

[Property binding](../src/standard/clip_filters.cpp) · [Bitmap cache](../src/render/movie_raster_cache.hpp) · [Displacement class](../src/standard/displacement_filter.cpp) · [Bitmap path](../src/standard/bitmap_effects.cpp) · [Display layer bounds](../src/render/movie_raster_filter_region.inc#L203) · [Pixel and capture checks](../tests/bitmap_displacement_and_shade.cpp)
