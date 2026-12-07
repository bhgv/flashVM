# Key.getCode

[Русский](../ru/Key.getCode.md)

Read the virtual code of the last known pressed key. Query isDown to tell whether that key is still held.

## Syntax

```actionscript
getCode():Number
```

## Result and behavior

Returns zero until the host publishes a key code. A release can leave the last code unchanged.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.589 introduced this implementation. FlashVM exposes Key when the host installs its keyboard namespace and publishes input. SDL player and DesktopIDE supply input to their own context.

## Example

```actionscript
var keyboard = new Object();
keyboard.onKeyDown = function() { trace(Key.getCode()); };
Key.addListener(keyboard);
```

## See also

[Key](Key.md) · [Key.getAscii](Key.getAscii.md) · [Key.isDown](Key.isDown.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#getCode%28%29)
