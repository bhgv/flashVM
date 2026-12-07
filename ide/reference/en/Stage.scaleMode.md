# Stage.scaleMode

[Русский](../ru/Stage.scaleMode.md)

Choose the viewport scaling rule. showAll keeps the whole frame visible, noBorder fills the viewport by cropping, exactFit stretches, and noScale preserves the authored pixel scale.

## Syntax

```actionscript
scaleMode:String
```

The default is `showAll`. An unrecognized value leaves the mode unchanged. The new value takes effect for layout immediately, and getters report host dimensions only in `noScale`. A later host resize calls [onResize](Stage.onResize.md) in that mode.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.2011 and later. Available in standalone and DisVM-paired FlashVM.

## Example

```actionscript
Stage.scaleMode = "noScale";
trace(Stage.width);
trace(Stage.height);
```

## See also

[Stage](Stage.md) · [Stage.align](Stage.align.md) · [Stage.width](Stage.width.md) · [Stage.height](Stage.height.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_VIEWPORT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#scaleMode)
