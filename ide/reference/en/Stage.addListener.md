# Stage.addListener

[Русский](../ru/Stage.addListener.md)

Subscribe an object to onResize. Registration persists until removal or context teardown.

## Syntax

```actionscript
addListener(listener:Object):Void
```

## Parameters

- `listener` — Listener object in the same context. Pass the same object to remove it.

Registering the same object twice leaves one subscription. The listener remains registered until removed or the VM context closes. Its [onResize](Stage.onResize.md) method receives no arguments.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.2011 and later. Available in standalone and DisVM-paired FlashVM.

## Example

```actionscript
var entry = new Object();
entry.onResize = function() { trace(Stage.width); };
Stage.addListener(entry);
```

## See also

[Stage](Stage.md) · [Stage.removeListener](Stage.removeListener.md) · [FlashVM implementation guide](../../../flashVM/doc/STAGE_VIEWPORT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#addListener%28%29)
