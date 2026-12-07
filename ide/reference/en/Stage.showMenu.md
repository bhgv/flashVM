# Stage.showMenu

[Русский](../ru/Stage.showMenu.md)

Store the preferred stage menu visibility. The classic player still controls which standard items it exposes.

## Syntax

```actionscript
showMenu:Boolean
```

The default is `true`. FlashVM stores the preference for the host. The SDL player has no classic Flash context menu.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.2011 and later. Available in standalone and DisVM-paired FlashVM.

## Example

```actionscript
Stage.showMenu = false;
trace(Stage.showMenu);
```

## See also

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_VIEWPORT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#showMenu)
