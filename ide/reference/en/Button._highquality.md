# Button._highquality

[Русский](../ru/Button._highquality.md)

Access the legacy numeric form of shared rendering quality. Prefer _quality for explicit names.

## Syntax

```actionscript
_highquality:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
trace(button._highquality);
```

## See also

[Button](Button.md) · [Button._quality](Button._quality.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_highquality)
