# flash.filters.DropShadowFilter.hideObject

[Русский](../ru/flash.filters.DropShadowFilter.hideObject.md)

Show the drop shadow without the original source image.

## Syntax

```actionscript
filter.hideObject:Boolean
```

## Result and errors

The default is false. Use this flag to control source visibility and set offset, blur and color to control the shadow. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `true`.

```actionscript
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
filter.hideObject = true;
trace(filter.hideObject);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.filters.DropShadowFilter.knockout](flash.filters.DropShadowFilter.knockout.md) · [flash.filters.DropShadowFilter.alpha](flash.filters.DropShadowFilter.alpha.md) · [MovieClip.filters](MovieClip.filters.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#hideObject)
