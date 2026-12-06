# TextField.onScroller

[Русский](../ru/TextField.onScroller.md)

Handle changes in the field's effective scroll state or range. This covers input and programmatic scrolling as well as layout changes that affect the scroll tuple.

## Syntax

```actionscript
field.onScroller = function(scrolledField:TextField):Void { /* ... */ };
```

## Parameters

- `scrolledField` — The source TextField for both the field handler and registered listener handlers.

## Result and errors

FlashVM publishes the new state first. It calls the field handler and then the listeners in registration order. A no-op change or clamping to the same values leaves the event silent.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Install the handler after laying out a narrow viewport and then change the first visible line. Output shows `2`.

```actionscript
function scrolled(source) {
    trace(source.scroll);
}
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field._height = 16;
field.text = "First\nSecond\nThird";
field.onScroller = scrolled;
field.scroll = 2;
```

[TextField](TextField.md) · [TextField.scroll](TextField.scroll.md) · [TextField.hscroll](TextField.hscroll.md) · [TextField.addListener](TextField.addListener.md) · [TextField.onChanged](TextField.onChanged.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL_EVENTS.md) · [Implementation](../../../flashVM/src/standard/text_listeners.cpp#L469) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#event:onScroller)
