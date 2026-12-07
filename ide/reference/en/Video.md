# Video

[Русский](../ru/Video.md)

Display an authored video symbol, a decoded NetStream or a granted Camera. The authored rectangle controls display geometry and decoded size describes the source picture.

## Syntax

```actionscript
Video
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM uses its SWF display and decoder support in both players. Optional MEDIA codecs, camera grants and stream providers depend on the host.

## Example

Place an authored Video named screen on the same timeline before running this code.

```actionscript
screen._width = 320;
screen._height = 240;
trace(screen.width);
```

## See also

[Video._width](Video._width.md) · [Video.attachVideo](Video.attachVideo.md) · [Video.clear](Video.clear.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html)
