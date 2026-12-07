# Key.isDown

[Русский](../ru/Key.isDown.md)

Test the current held state of a single virtual key. Several slots can be held at the same time.

## Syntax

```actionscript
isDown(code:Number):Boolean
```

## Parameters

- `code` — Virtual code 1–255. Use a Key constant when available. Missing or out-of-range values return false.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.589 introduced this implementation. FlashVM exposes Key when the host installs its keyboard namespace and publishes input. SDL player and DesktopIDE supply input to their own context.

## Example

```actionscript
trace(Key.isDown(Key.SHIFT));
```

## See also

[Key](Key.md) · [Key.isToggled](Key.isToggled.md) · [Key.SHIFT](Key.SHIFT.md) · [FlashVM implementation guide](../../../flashVM/doc/KEYBOARD.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#isDown%28%29)
