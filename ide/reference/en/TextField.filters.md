# TextField.filters

[Русский](../ru/TextField.filters.md)

Read or replace the raster effects assigned to a text field in SWF 8.

## Syntax

```actionscript
field.filters:Array
```

## Result and errors

Assign an array of supported filter objects in application order. The current effect parameters are copied. Clear the list with an empty array. Font and raster support remain required to draw the result.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `0`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.filters = [];
var effects = field.filters;
trace(effects.length);
```

[Types of filters](flash.filters.md) · [TextField](TextField.md) · [MovieClip.filters](MovieClip.filters.md) · [TextField.textColor](TextField.textColor.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L3002) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#filters)
