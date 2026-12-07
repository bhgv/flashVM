# Key.CAPSLOCK

[Русский](../ru/Key.CAPSLOCK.md)

Virtual key code 20 for Caps Lock. Pass the named code to isToggled.

## Syntax

```actionscript
CAPSLOCK:Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.589 introduced this implementation. FlashVM exposes Key when the host installs its keyboard namespace and publishes input. SDL player and DesktopIDE supply input to their own context.

## Example

```actionscript
trace(Key.CAPSLOCK); // 20
```

## See also

[Key](Key.md) · [Key.isToggled](Key.isToggled.md) · [Key.getCode](Key.getCode.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#CAPSLOCK)
