# flash.filters.GlowFilter.inner

[Русский](../ru/flash.filters.GlowFilter.inner.md)

Select an interior effect when true or an exterior effect when false.

## Syntax

```actionscript
filter.inner:Boolean
```

## Result and errors

Defaults to false. An interior effect is limited by the source silhouette, which is useful when the artwork must stay inside its bounds. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `true`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.inner = true;
trace(filter.inner);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.knockout](flash.filters.GlowFilter.knockout.md) · [flash.filters.GlowFilter.strength](flash.filters.GlowFilter.strength.md) · [MovieClip.filters](MovieClip.filters.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#inner)
