# flash.filters.DropShadowFilter.clone

[Русский](../ru/flash.filters.DropShadowFilter.clone.md)

Copy the effect options into a separate DropShadowFilter.

## Syntax

```actionscript
filter.clone():DropShadowFilter
```

## Result and errors

Returns an independent filter with the normalized current options. Changing the copy's properties leaves the original in place.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Change the strength on the clone. Output shows the original strength `1`.

```actionscript
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
var copy = filter.clone();
copy.strength = 4;
trace(filter.strength);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_classes.cpp#L117) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#clone%28%29)
