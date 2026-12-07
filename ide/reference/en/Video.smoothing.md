# Video.smoothing

[Русский](../ru/Video.smoothing.md)

Choose interpolation for scaled video. False selects nearest-neighbor sampling in FlashVM.

## Syntax

```actionscript
smoothing:Boolean
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Available in FlashVM after the corresponding Video prototype has been initialized by a placed Video.

## Example

Place an authored Video named screen on the timeline.

```actionscript
screen.smoothing = true;
trace(screen.smoothing);
```

## See also

[Video._width](Video._width.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#smoothing)
