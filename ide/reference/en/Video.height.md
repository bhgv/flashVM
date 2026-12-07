# Video.height

[Русский](../ru/Video.height.md)

Decode height in pixels of the last available source frame. Scaling the display does not change this dimension.

## Syntax

```actionscript
height:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Available in FlashVM after the corresponding Video prototype has been initialized by a placed Video.

## Example

Place an authored Video named screen on the timeline.

```actionscript
trace(screen.height);
```

## See also

[Video._height](Video._height.md) · [Video.width](Video.width.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#height)
