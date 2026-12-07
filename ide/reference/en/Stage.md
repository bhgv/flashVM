# Stage

[Русский](../ru/Stage.md)

Configure how the host viewport displays a movie and observe resize events.

## Syntax

```actionscript
Stage
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM currently leaves the Stage namespace unimplemented. Use this example in a classic player. FlashVM viewport configuration belongs to its embedding host.

## Example

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
trace(Stage.width);
```

## See also

[Stage.scaleMode](Stage.scaleMode.md) · [Stage.align](Stage.align.md) · [Stage.addListener](Stage.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_QUALITY.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html)
