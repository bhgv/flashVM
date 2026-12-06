# flash.filters.GradientBevelFilter.clone

[Русский](../ru/flash.filters.GradientBevelFilter.clone.md)

Copy the effect options into a separate GradientBevelFilter.

## Syntax

```actionscript
filter.clone():GradientBevelFilter
```

## Result and errors

Returns an independent filter with the normalized current options. The three ramp arrays are copied. Changing the copy's properties leaves the original in place.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Change the last color of the clone. The original remains white at that stop, so Output shows `16777215`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
var copy = filter.clone();
var colors = copy.colors;
colors[1] = 65280;
var original = filter.colors;
trace(original[1]);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_classes.cpp#L117) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#clone%28%29)
