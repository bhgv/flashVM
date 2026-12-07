# Button._height

[Русский](../ru/Button._height.md)

Read or set the rendered vertical extent in pixels. Assigning a value changes the vertical scale.

## Syntax

```actionscript
_height:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
button._height = 40;
trace(button._height);
```

## See also

[Button](Button.md) · [Button._width](Button._width.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_height)
