# Mouse

[Русский](../ru/Mouse.md)

Subscribe to the host's primary pointer and request visibility for the native cursor. MovieClip coordinates describe where it is.

## Syntax

```actionscript
Mouse
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.595 introduced this implementation. FlashVM receives primary pointer events from the host, including a primary touch contact.

## Example

```actionscript
var oldState = Mouse.hide();
trace(oldState);
Mouse.show();
```

## See also

[Mouse.hide](Mouse.hide.md) · [Mouse.show](Mouse.show.md) · [Mouse.addListener](Mouse.addListener.md) · [MovieClip._xmouse](MovieClip._xmouse.md) · [MovieClip._ymouse](MovieClip._ymouse.md) · [FlashVM implementation guide](../../../flashVM/doc/MOUSE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html)
