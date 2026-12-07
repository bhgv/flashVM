# Button.blendMode

[Русский](../ru/Button.blendMode.md)

Set how the button's pixels combine with earlier drawing. FlashVM accepts a named mode or its numeric selector and returns the mode name.

## Syntax

```actionscript
blendMode:Object
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
button.blendMode = "multiply";
trace(button.blendMode);
```

## See also

[Button](Button.md) · [Button.filters](Button.filters.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#blendMode)
