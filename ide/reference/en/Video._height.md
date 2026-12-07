# Video._height

[Русский](../ru/Video._height.md)

Read or set the rendered height in stage pixels. It is defined by the authored display rectangle even if no frame is present.

## Syntax

```actionscript
_height:Number
```

## Availability

- Classic Flash Player 8 documents this property as read-only. FlashVM also supports setting the authored extent.
- FlashVM uses its SWF display and decoder support in both players. Optional MEDIA codecs, camera grants and stream providers depend on the host.

## Example

Place an authored Video named screen on the same timeline before running this code.

```actionscript
screen._height = 240;
trace(screen._height);
```

## See also

[Video](Video.md) · [Video._width](Video._width.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#_height)
