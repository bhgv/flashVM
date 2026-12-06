# TextField.removeListener

[Русский](../ru/TextField.removeListener.md)

Unregister a listener from this field using the same object identity.

## Syntax

```actionscript
field.removeListener(listener:Object):Boolean
```

## Parameters

- `listener` — A listener object in the same FlashVM context.

## Result and errors

Returns true if an existing registration was removed, false if the listener was absent. It affects later delivery; recipients already captured for an in-progress event can still be called.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Run in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
var observer = [];
field.addListener(observer);
trace(field.removeListener(observer));
```

[TextField](TextField.md) · [TextField.addListener](TextField.addListener.md) · [TextField.onChanged](TextField.onChanged.md) · [TextField.onScroller](TextField.onScroller.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL_EVENTS.md) · [Implementation](../../../flashVM/src/standard/text_listeners.cpp#L355) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#removeListener%28%29)
