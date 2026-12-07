# Stage.scaleMode

[Русский](../ru/Stage.scaleMode.md)

Choose the viewport scaling rule. showAll keeps the whole frame visible, noBorder fills the viewport by cropping, exactFit stretches, and noScale preserves the authored pixel scale.

## Syntax

```actionscript
scaleMode:String
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM currently leaves the Stage namespace unimplemented. Use this example in a classic player. FlashVM viewport configuration belongs to its embedding host.

## Example

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.width);
trace(Stage.height);
```

## See also

[Stage](Stage.md) · [Stage.align](Stage.align.md) · [Stage.width](Stage.width.md) · [Stage.height](Stage.height.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_QUALITY.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#scaleMode)
