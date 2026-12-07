# Stage.align

[Русский](../ru/Stage.align.md)

Choose the edge or corner used to position the movie inside the viewport. An empty value centers both axes.

## Syntax

```actionscript
align:String
```

## Result and behavior

Use T or B for top or bottom, L or R for left or right, or combine axes, for example TL or BR.

Assignments outside the listed values center the frame. The getter returns an empty string for that alignment.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.2011 and later. Available in standalone and DisVM-paired FlashVM.

## Example

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
trace(Stage.align);
```

## See also

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_VIEWPORT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#align)
