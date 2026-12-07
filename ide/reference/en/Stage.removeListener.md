# Stage.removeListener

[Русский](../ru/Stage.removeListener.md)

Unsubscribe a previously registered object. Pass its exact identity.

## Syntax

```actionscript
removeListener(listener:Object):Boolean
```

## Parameters

- `listener` — Listener object in the same context. Pass the same object to remove it.

## Result and behavior

Returns whether that object was removed. Later deliveries omit it.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM currently leaves the Stage namespace unimplemented. Use this example in a classic player. FlashVM viewport configuration belongs to its embedding host.

## Example

```actionscript
var entry = new Object();
entry.onResize = function() { trace(Stage.width); };
Stage.addListener(entry);
trace(Stage.removeListener(entry));
```

## See also

[Stage](Stage.md) · [Stage.addListener](Stage.addListener.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_QUALITY.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#removeListener%28%29)
