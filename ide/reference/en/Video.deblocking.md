# Video.deblocking

[Русский](../ru/Video.deblocking.md)

Request a decoder deblocking mode. FlashVM accepts values 0–7. Its FFmpeg path uses mode 1 to disable the loop filter and the codec defaults for other modes.

## Syntax

```actionscript
deblocking:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Available in FlashVM after the corresponding Video prototype has been initialized by a placed Video.

## Example

Place an authored Video named screen on the timeline.

```actionscript
screen.deblocking = 1;
trace(screen.deblocking);
```

## See also

[Video.smoothing](Video.smoothing.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#deblocking)
