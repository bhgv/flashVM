# TextField.onChanged

[Русский](../ru/TextField.onChanged.md)

Observe edits made by committed user text or editing keys in an input field.

## Syntax

```actionscript
field.onChanged = function():Void { /* ... */ };
listener.onChanged = function(changedField:TextField):Void { /* ... */ };
```

## Parameters

- `changedField` — Registered listeners receive the TextField that was edited. In FlashVM the direct field handler is called with the field as its receiver and no explicit argument.

## Result and errors

FlashVM publishes the edit and then calls the field handler followed by registered listeners. Reading `text` in the callback sees the new content. Script assignments and replacements use their ordinary programmatic semantics.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Run in a window with a font, focus the field, and type one character. Output shows the new text from the field's own handler.

```actionscript
function changed() {
    trace(this.text);
}
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.border = true;
field.onChanged = changed;
Selection.setFocus(field);
```

[TextField](TextField.md) · [TextField.type](TextField.type.md) · [TextField.addListener](TextField.addListener.md) · [TextField.onScroller](TextField.onScroller.md) · [TextField.text](TextField.text.md) · [Provider guide](../../../flashVM/doc/INPUT_TEXT.md) · [Implementation](../../../flashVM/src/standard/text_edit.cpp#L130) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#event:onChanged)
