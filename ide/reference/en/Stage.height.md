# Stage.height

[Русский](../ru/Stage.height.md)

Read the logical stage height in pixels. With noScale it follows the host viewport size.

## Syntax

```actionscript
height:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM currently leaves the Stage namespace unimplemented. Use this example in a classic player. FlashVM viewport configuration belongs to its embedding host.

## Example

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.height);
```

## See also

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [Stage.addListener](Stage.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_QUALITY.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#height)
