# TextField.variable

[Русский](../ru/TextField.variable.md)

Bind an attached field to an AVM1 variable in its containing timeline or a named target. An empty binding is the default.

## Syntax

```actionscript
field.variable:String
```

## Result and errors

Use a simple variable name or a supported target-qualified path. FlashVM pulls a bound value before text access and drawing and pushes edits back to the same slot. Use an empty string to remove the binding.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Set a bound variable, read the field and change it through the field. Output shows `Ready`, then `Done`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
_root.captionValue = "Ready";
field.variable = "captionValue";
trace(field.text);
field.text = "Done";
trace(_root.captionValue);
```

[TextField](TextField.md) · [TextField.text](TextField.text.md) · [TextField.htmlText](TextField.htmlText.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text_binding.cpp#L116) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#variable)
