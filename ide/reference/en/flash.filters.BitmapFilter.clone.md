# flash.filters.BitmapFilter.clone

[Русский](../ru/flash.filters.BitmapFilter.clone.md)

Copy the filter as a separate BitmapFilter instance.

## Syntax

```actionscript
filter.clone():BitmapFilter
```

## Result and errors

Returns a new empty base instance when called on a valid base filter. Concrete classes override clone to copy their own parameters.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Set a script property on the copy, then read the original. Output shows `undefined`.

```actionscript
var base = flash.filters.BitmapFilter();
var copy = base.clone();
copy.marker = "copy";
trace(base.marker);
```

[flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/filter.cpp#L166) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BitmapFilter.html#clone%28%29)
