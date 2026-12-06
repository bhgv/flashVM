# flash.filters.BlurFilter.clone

[Русский](../ru/flash.filters.BlurFilter.clone.md)

Copy the filter as a separate BlurFilter instance.

## Syntax

```actionscript
filter.clone():BlurFilter
```

## Result and errors

Returns a new BlurFilter with its own horizontal and vertical widths and pass count. Later writes to one instance affect only that instance.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change the cloned width, then inspect the original. Output shows `3`.

```actionscript
var original = flash.filters.BlurFilter(3, 5, 1);
var copy = original.clone();
copy.blurX = 9;
trace(original.blurX);
```

[flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [Provider guide](../../../flashVM/doc/BLUR_FILTER.md) · [Implementation](../../../flashVM/src/standard/blur.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html#clone%28%29)
