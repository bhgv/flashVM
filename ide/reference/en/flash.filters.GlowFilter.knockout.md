# flash.filters.GlowFilter.knockout

[Русский](../ru/flash.filters.GlowFilter.knockout.md)

Show the shaded effect with the source knocked out. The default is false.

## Syntax

```actionscript
filter.knockout:Boolean
```

## Result and errors

Use a transparent target to retain the resulting coverage and transparent areas. This option is evaluated when applying or capturing the filter. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `true`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.knockout = true;
trace(filter.knockout);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.inner](flash.filters.GlowFilter.inner.md) · [flash.filters.GlowFilter.strength](flash.filters.GlowFilter.strength.md) · [MovieClip.filters](MovieClip.filters.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#knockout)
