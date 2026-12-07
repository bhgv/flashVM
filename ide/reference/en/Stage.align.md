# Stage.align

[Русский](../ru/Stage.align.md)

Choose the edge or corner used to position the movie inside the viewport. An empty value centers both axes.

## Syntax

```actionscript
align:String
```

## Result and behavior

Use T or B for top or bottom, L or R for left or right, or combine axes, for example TL or BR.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM currently leaves the Stage namespace unimplemented. Use this example in a classic player. FlashVM viewport configuration belongs to its embedding host.

## Example

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
trace(Stage.align);
```

## See also

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_QUALITY.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#align)
