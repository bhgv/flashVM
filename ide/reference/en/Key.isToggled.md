# Key.isToggled

[Русский](../ru/Key.isToggled.md)

Check persistent lock state independently of whether the key is held. FlashVM supplies Caps Lock and Num Lock.

## Syntax

```actionscript
isToggled(code:Number):Boolean
```

## Parameters

- `code` — Key.CAPSLOCK or 144 for Num Lock in FlashVM. Other slots return false.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.589 introduced this implementation. FlashVM exposes Key when the host installs its keyboard namespace and publishes input. SDL player and DesktopIDE supply input to their own context.

## Example

```actionscript
trace(Key.isToggled(Key.CAPSLOCK));
```

## See also

[Key](Key.md) · [Key.CAPSLOCK](Key.CAPSLOCK.md) · [Key.isDown](Key.isDown.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#isToggled%28%29)
