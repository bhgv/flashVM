# TextField.password

[Русский](../ru/TextField.password.md)

Mask the displayed field text. The initial setting is false.

## Syntax

```actionscript
field.password:Boolean
```

## Result and errors

When true, each Unicode scalar uses an asterisk glyph, with line breaks preserved. `text` and selection indices refer to the original content, so handle the text as sensitive data in your application.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.password = true;
trace(field.password);
```

[TextField](TextField.md) · [TextField.text](TextField.text.md) · [TextField.type](TextField.type.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2148) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#password)
