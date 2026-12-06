# flash.filters.ColorMatrixFilter.matrix

[Русский](../ru/flash.filters.ColorMatrixFilter.matrix.md)

Read or set the twenty row-major coefficients. Indices 4, 9, 14 and 19 are the output red, green, blue and alpha offsets.

## Syntax

```actionscript
filter.matrix:Array
```

## Result and errors

Every read returns a fresh Array. Assign edited coefficients back to the filter to use them. The filter copies the assigned values after checking that all twenty are finite and bounded.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Modify the detached green offset. Output shows `0` before reassignment and `24` afterwards.

```actionscript
var filter = flash.filters.ColorMatrixFilter();
var matrix = filter.matrix;
matrix[9] = 24;
var before = filter.matrix;
trace(before[9]);
filter.matrix = matrix;
var after = filter.matrix;
trace(after[9]);
```

[flash.filters.ColorMatrixFilter](flash.filters.ColorMatrixFilter.md) · [flash.filters.ColorMatrixFilter.clone](flash.filters.ColorMatrixFilter.clone.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/COLOR_MATRIX_FILTER.md) · [Implementation](../../../flashVM/src/standard/filter.cpp#L178) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html#matrix)
