# Button._parent

[Русский](../ru/Button._parent.md)

Read the MovieClip containing this button. Reach sibling instances through that clip.

## Syntax

```actionscript
_parent:MovieClip
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
trace(button._parent._name);
```

## See also

[Button](Button.md) · [MovieClip._parent](MovieClip._parent.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_parent)
