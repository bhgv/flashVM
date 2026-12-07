# Button.filters

[Русский](../ru/Button.filters.md)

Assign an array of supported filters. FlashVM copies the accepted filter settings and applies them during rendering.

## Syntax

```actionscript
filters:Array
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
var blur = new flash.filters.BlurFilter(3, 3, 1);
button.filters = [blur];
trace(button.filters.length);
```

## See also

[Button](Button.md) · [flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [Button.cacheAsBitmap](Button.cacheAsBitmap.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#filters)
