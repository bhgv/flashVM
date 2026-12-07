# Stage.showMenu

[Русский](../ru/Stage.showMenu.md)

Store the preferred stage menu visibility. The classic player still controls which standard items it exposes.

## Syntax

```actionscript
showMenu:Boolean
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM currently leaves the Stage namespace unimplemented. Use this example in a classic player. FlashVM viewport configuration belongs to its embedding host.

## Example

```actionscript
Stage.showMenu = false;
trace(Stage.showMenu);
```

## See also

[Stage](Stage.md) · [Stage.scaleMode](Stage.scaleMode.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_QUALITY.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#showMenu)
