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
DropShadowFilter, GlowFilter, BevelFilter, GradientGlowFilter and
GradientBevelFilter. The last five provide constructors, editable options
and `clone()`. The array contains typed copies, including for filters that
came from a PlaceObject3 record. The renderer reads bounded values from the
first 32 array positions and copies the supported entries.

The scene holds its own parameters, which survive graph transport. A later
timeline control can replace or clear them. The current implementation
normalizes shade options on construction, cloning and assignment. Full
Flash property coercion and raster parity require reference comparisons.
DisplacementMapFilter, the five shade effects in
BitmapData.applyFilter and persistent bitmap caching remain open.

[Property binding](../src/standard/clip_filters.cpp) · [Shade classes](../src/standard/shade_filter_classes.cpp) · [Scene regression](../tests/swf_display_effects.cpp) · [TextField regression](../tests/swf_edit_text.cpp)
