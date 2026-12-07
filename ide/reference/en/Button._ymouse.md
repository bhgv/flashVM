# Button._ymouse

[Русский](../ru/Button._ymouse.md)

Read the vertical pointer coordinate in the button's own coordinate system, in pixels.

## Syntax

```actionscript
_ymouse:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
trace(button._ymouse);
```

## See also

[Button](Button.md) · [Button._xmouse](Button._xmouse.md) · [Mouse](Mouse.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_ymouse)
