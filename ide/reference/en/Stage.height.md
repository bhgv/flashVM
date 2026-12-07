# Stage.height

[Русский](../ru/Stage.height.md)

Read the logical stage height in pixels. With noScale it follows the host viewport size.

## Syntax

```actionscript
height:Number
```

Read-only. In `showAll`, `noBorder` and `exactFit`, the result is the height authored in the SWF header. In `noScale`, the host height is reported in logical pixels. Until a host reports a size, the authored height is returned. See [Stage.width](Stage.width.md) for the other axis.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.2011 and later. Available in standalone and DisVM-paired FlashVM.

## Example

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.height);
```

## See also

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [Stage.addListener](Stage.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_VIEWPORT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#height)
