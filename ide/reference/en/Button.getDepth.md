# Button.getDepth

[Русский](../ru/Button.getDepth.md)

Return the button's display-list depth within its parent MovieClip.

## Syntax

```actionscript
getDepth():Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
trace(button.getDepth());
```

## See also

[Button](Button.md) · [Button._parent](Button._parent.md) · [MovieClip.getDepth](MovieClip.getDepth.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#getDepth%28%29)
