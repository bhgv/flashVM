# Video.clear

[Русский](../ru/Video.clear.md)

Clear the currently displayed picture while preserving the transform, playback position and last decoded size.

## Syntax

```actionscript
clear():Void
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM uses its SWF display and decoder support in both players. Optional MEDIA codecs, camera grants and stream providers depend on the host.

## Example

Place an authored Video named screen on the same timeline before running this code.

```actionscript
screen.clear();
trace(screen._width);
```

## See also

[Video](Video.md) · [Video.attachVideo](Video.attachVideo.md) · [NetStream.pause](NetStream.pause.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#clear%28%29)
