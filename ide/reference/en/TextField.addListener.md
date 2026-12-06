# TextField.addListener

[Русский](../ru/TextField.addListener.md)

Register an object to receive events from this field. Implement `onScroller` or `onChanged` on the listener as needed.

## Syntax

```actionscript
field.addListener(listener:Object):Boolean
```

## Parameters

- `listener` — A listener object in the same FlashVM context.

## Result and errors

Returns true on success, including an already registered identity; an invalid non-object input returns false. Registration order is kept, and a field may retain up to 4096 listeners.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Run in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
var observer = [];
trace(field.addListener(observer));
```

[TextField](TextField.md) · [TextField.removeListener](TextField.removeListener.md) · [TextField.onChanged](TextField.onChanged.md) · [TextField.onScroller](TextField.onScroller.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL_EVENTS.md) · [Implementation](../../../flashVM/src/standard/text_listeners.cpp#L233) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#addListener%28%29)
