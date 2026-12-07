# Button

[Русский](../ru/Button.md)

Represent an authored timeline button with Up, Over, Down and Hit states. The hit geometry controls input. The visible states control the artwork.

## Syntax

```actionscript
Button
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
button.onRelease = function() { trace("Selected"); };
```

## See also

[Button.getDepth](Button.getDepth.md) · [Button.hitTest](Button.hitTest.md) · [Button.setMask](Button.setMask.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html)
