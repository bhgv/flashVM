# Key.getAscii

[Русский](../ru/Key.getAscii.md)

Read the ASCII code associated with the latest keyboard transition published by the host. Read TextField.text for committed Unicode text.

## Syntax

```actionscript
getAscii():Number
```

## Result and behavior

Returns an ASCII code or zero when absent. Keyboard code and text are separate pieces of state.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.589 introduced this implementation. FlashVM exposes Key when the host installs its keyboard namespace and publishes input. SDL player and DesktopIDE supply input to their own context.

## Example

```actionscript
var keyboard = new Object();
keyboard.onKeyDown = function() { trace(Key.getAscii()); };
Key.addListener(keyboard);
```

## See also

[Key](Key.md) · [Key.getCode](Key.getCode.md) · [TextField.text](TextField.text.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#getAscii%28%29)
