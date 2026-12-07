# Button.cacheAsBitmap

[Русский](../ru/Button.cacheAsBitmap.md)

Request reusable raster pixels for the button. With a supported active filter the getter can report true regardless of the script's flag.

## Syntax

```actionscript
cacheAsBitmap:Boolean
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
button.cacheAsBitmap = true;
trace(button.cacheAsBitmap);
```

## See also

[Button](Button.md) · [Button.filters](Button.filters.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#cacheAsBitmap)
