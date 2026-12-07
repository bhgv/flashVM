# Video._width

[Русский](../ru/Video._width.md)

Read or set the rendered width in stage pixels. Scaling the rectangle preserves the decoded pixel width.

## Syntax

```actionscript
_width:Number
```

## Availability

- Classic Flash Player 8 documents this property as read-only. FlashVM also supports setting the authored extent.
- FlashVM uses its SWF display and decoder support in both players. Optional MEDIA codecs, camera grants and stream providers depend on the host.

## Example

Place an authored Video named screen on the same timeline before running this code.

```actionscript
screen._width = 320;
trace(screen._width);
```

## See also

[Video](Video.md) · [Video._height](Video._height.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#_width)
