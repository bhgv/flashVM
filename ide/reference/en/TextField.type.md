# TextField.type

[Русский](../ru/TextField.type.md)

Choose whether the field displays text or accepts keyboard editing. A new field is `dynamic`.

## Syntax

```actionscript
field.type:String
```

## Result and errors

Set `input` to let a visible, attached field take text focus. Set `dynamic` for a display field. Script writes to `text` work in both modes.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `input`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
trace(field.type);
```

[TextField](TextField.md) · [TextField.selectable](TextField.selectable.md) · [TextField.maxChars](TextField.maxChars.md) · [TextField.restrict](TextField.restrict.md) · [TextField.onChanged](TextField.onChanged.md) · [Provider guide](../../../flashVM/doc/INPUT_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2968) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#type)
