# flash.filters.ColorMatrixFilter.clone

[Русский](../ru/flash.filters.ColorMatrixFilter.clone.md)

Copy the filter as a separate ColorMatrixFilter instance.

## Syntax

```actionscript
filter.clone():ColorMatrixFilter
```

## Result and errors

Returns an independent filter with the same coefficient values. Reassigning an array to either filter changes only that filter.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Set red offset 40 on the copy and check the original's offset. Output shows `0`.

```actionscript
var base = flash.filters.ColorMatrixFilter();
var copy = base.clone();
var values = copy.matrix;
values[4] = 40;
copy.matrix = values;
var original = base.matrix;
trace(original[4]);
```

[flash.filters.ColorMatrixFilter](flash.filters.ColorMatrixFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [Provider guide](../../../flashVM/doc/COLOR_MATRIX_FILTER.md) · [Implementation](../../../flashVM/src/standard/filter.cpp#L153) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html#clone%28%29)
