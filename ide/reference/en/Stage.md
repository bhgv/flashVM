# Stage

[Русский](../ru/Stage.md)

Configure how the host viewport displays a movie and observe resize events.

## Syntax

```actionscript
Stage
```

The single Stage object describes the whole movie viewport. It can be shared by clips in the same context. Embedded clips and IDE panels have their own bounds. For a live window size, set [scaleMode](Stage.scaleMode.md) to `noScale` and subscribe to [onResize](Stage.onResize.md).

![showAll, noBorder, exactFit and noScale](../images/stage-scale.svg)

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.2011 and later. Available in standalone and DisVM-paired FlashVM.

## Example

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
trace(Stage.width);
```

## See also

[Stage.scaleMode](Stage.scaleMode.md) · [Stage.align](Stage.align.md) · [Stage.addListener](Stage.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_VIEWPORT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html)
