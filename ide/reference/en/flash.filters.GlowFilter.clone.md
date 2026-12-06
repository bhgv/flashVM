# flash.filters.GlowFilter.clone

[Русский](../ru/flash.filters.GlowFilter.clone.md)

Copy the effect options into a separate GlowFilter.

## Syntax

```actionscript
filter.clone():GlowFilter
```

## Result and errors

Returns an independent filter with the normalized current options. Changing the copy's properties leaves the original in place.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Change the strength on the clone. Output shows the original strength `2`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
var copy = filter.clone();
copy.strength = 4;
trace(filter.strength);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_classes.cpp#L117) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#clone%28%29)
