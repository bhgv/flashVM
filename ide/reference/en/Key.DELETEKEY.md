# Key.DELETEKEY

[Русский](../ru/Key.DELETEKEY.md)

Virtual key code 46 for Delete. Pass the named code to isDown.

## Syntax

```actionscript
DELETEKEY:Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.589 introduced this implementation. FlashVM exposes Key when the host installs its keyboard namespace and publishes input. SDL player and DesktopIDE supply input to their own context.

## Example

```actionscript
trace(Key.DELETEKEY); // 46
```

## See also

[Key](Key.md) · [Key.isDown](Key.isDown.md) · [Key.getCode](Key.getCode.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#DELETEKEY)
