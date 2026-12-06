# flash.filters.BevelFilter.type

[Русский](../ru/flash.filters.BevelFilter.type.md)

Choose `inner`, `outer`, or `full` to place the effect relative to the source contour.

## Syntax

```actionscript
filter.type:String
```

## Result and errors

The default is `inner`. Use `outer` for exterior coverage and `full` when the effect can cover both sides of the edge. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `outer`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.type = "outer";
trace(filter.type);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.filters.BevelFilter.distance](flash.filters.BevelFilter.distance.md) · [flash.filters.BevelFilter.knockout](flash.filters.BevelFilter.knockout.md) · [MovieClip.filters](MovieClip.filters.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#type)
