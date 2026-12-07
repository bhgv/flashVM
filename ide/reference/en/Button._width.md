# Button._width

[Русский](../ru/Button._width.md)

Read or set the rendered horizontal extent in pixels. Assigning a value changes the horizontal scale.

## Syntax

```actionscript
_width:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
button._width = 120;
trace(button._width);
```

## See also

[Button](Button.md) · [Button._height](Button._height.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_width)
