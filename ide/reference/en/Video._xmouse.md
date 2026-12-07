# Video._xmouse

[Русский](../ru/Video._xmouse.md)

Read the current horizontal pointer coordinate relative to the Video in pixels.

## Syntax

```actionscript
_xmouse:Number
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM uses its SWF display and decoder support in both players. Optional MEDIA codecs, camera grants and stream providers depend on the host.

## Example

Place an authored Video named screen on the same timeline before running this code.

```actionscript
trace(screen._xmouse);
```

## See also

[Video](Video.md) · [Video._ymouse](Video._ymouse.md) · [Mouse](Mouse.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#_xmouse)
