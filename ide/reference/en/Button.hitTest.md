# Button.hitTest

[Русский](../ru/Button.hitTest.md)

Check a point against the authored button. Use the shape flag to test its Hit geometry or omit it to use bounds.

## Syntax

```actionscript
hitTest(x:Number, y:Number, [shapeFlag:Boolean]):Boolean
```

## Parameters

- `x` — Horizontal point coordinate in effective root pixels.
- `y` — Vertical point coordinate in effective root pixels.
- `shapeFlag` — True tests shape and applicable mask. False or omitted tests the bounds.

## Result and behavior

Returns a Boolean. Any active mask limits the button's hit area.

## Availability

- FlashVM addition to authored buttons. Its display hit testing is shared by the standalone and paired players.

## Example

Place an authored button named actionButton on the root timeline. Adjust the test point to its Hit state.

```actionscript
var button = _root.actionButton;
trace(button.hitTest(20, 10, true));
```

## See also

[Button](Button.md) · [Button.setMask](Button.setMask.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md)
