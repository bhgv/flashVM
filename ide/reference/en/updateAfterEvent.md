# updateAfterEvent

[Русский](../ru/updateAfterEvent.md)

Ask the player to repaint when the current supported input event or interval callback finishes. FlashVM queues a redraw request for its host. The call only has an effect within an eligible event.

## Syntax

```actionscript
updateAfterEvent() : Void
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 5 through 8. The implementation is shared by the standalone and DisVM-paired players. FlashVM implementation was introduced in [0.623](../../../flashVM/doc/UPDATE_AFTER_EVENT.md).

## Example

```actionscript
this.onMouseMove = function() {
    cursor_mc._x = _xmouse;
    cursor_mc._y = _ymouse;
    updateAfterEvent();
};
```

## See also

[Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#updateAfterEvent%28%29)
