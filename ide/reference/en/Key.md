# Key

[Русский](../ru/Key.md)

Read virtual keyboard state or subscribe to key transitions. Use polling for held modifiers and a listener for one action per transition.

## Syntax

```actionscript
Key
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.589 introduced this implementation. FlashVM exposes Key when the host installs its keyboard namespace and publishes input. SDL player and DesktopIDE supply input to their own context.

## Example

```actionscript
var keyboard = new Object();
keyboard.onKeyDown = function() { if (Key.isDown(Key.LEFT)) { trace("Left"); } };
Key.addListener(keyboard);
```

## See also

[Key.isDown](Key.isDown.md) · [Key.getCode](Key.getCode.md) · [Key.addListener](Key.addListener.md) · [Key.removeListener](Key.removeListener.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html)
