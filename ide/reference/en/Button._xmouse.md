# Button._xmouse

[Русский](../ru/Button._xmouse.md)

Read the horizontal pointer coordinate in the button's own coordinate system, in pixels.

## Syntax

```actionscript
_xmouse:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
trace(button._xmouse);
```

## See also

[Button](Button.md) · [Button._ymouse](Button._ymouse.md) · [Key](Key.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_xmouse)
