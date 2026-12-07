# Button._quality

[Русский](../ru/Button._quality.md)

Read or request the shared rendering quality. FlashVM normalizes named values through the stage quality policy.

## Syntax

```actionscript
_quality:String
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
button._quality = "HIGH";
trace(button._quality);
```

## See also

[Button](Button.md) · [Button._highquality](Button._highquality.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_quality)
