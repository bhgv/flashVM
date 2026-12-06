# flash.filters.GradientGlowFilter.clone

[Русский](../ru/flash.filters.GradientGlowFilter.clone.md)

Copy the effect options into a separate GradientGlowFilter.

## Syntax

```actionscript
filter.clone():GradientGlowFilter
```

## Result and errors

Returns an independent filter with the normalized current options. The three ramp arrays are copied. Changing the copy's properties leaves the original in place.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Change the last color of the clone. The original remains white at that stop, so Output shows `16777215`.

```actionscript
var filter = flash.filters.GradientGlowFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
var copy = filter.clone();
var colors = copy.colors;
colors[1] = 65280;
var original = filter.colors;
trace(original[1]);
```

[flash.filters.GradientGlowFilter](flash.filters.GradientGlowFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_classes.cpp#L117) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientGlowFilter.html#clone%28%29)
